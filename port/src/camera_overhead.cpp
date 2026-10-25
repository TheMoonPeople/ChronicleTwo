#include "common.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <utility>

#include "camera_overhead.hpp"
#include "mapparts.hpp"
#include "mdslist.hpp"
#include "mg_math.hpp"
#include "mg_visual.hpp"
#include "mglib.hpp"

namespace camera_overhead {
namespace {
struct Node {
    int                 index; // Position in the root's frame_list.
    mgCFrame           *frame; // That frame when recorded; a mismatch means the arena was reused.
    std::vector<CCPoly> polys; // Triangles in the frame's own space.
};

struct Model {
    int               frame_num;
    std::vector<Node> nodes;
};

std::unordered_map<const mgCFrame *, Model> &Models() {
    static std::unordered_map<const mgCFrame *, Model> models;
    return models;
}

void Apply(float (*matrix)[4], const float *in, float *out) {
    sceVu0FVECTOR source = {in[0], in[1], in[2], 1.0f};
    sceVu0FVECTOR result;
    sceVu0ApplyMatrix(result, matrix, source);
    out[0] = result[0];
    out[1] = result[1];
    out[2] = result[2];
    out[3] = 1.0f;
}

bool Overlaps(const CCPoly &poly, const mgVu0FBOX &box) {
    for (int axis = 0; axis < 3; ++axis) {
        const float low = std::min({poly.vertex[0][axis], poly.vertex[1][axis], poly.vertex[2][axis]});
        const float high = std::max({poly.vertex[0][axis], poly.vertex[1][axis], poly.vertex[2][axis]});
        if (high < box.min[axis] || low > box.max[axis]) {
            return false;
        }
    }
    return true;
}
} // namespace

bool Applies(std::string_view model_name) {
    const auto slash = model_name.find_last_of("/\\");
    if (slash != std::string_view::npos) {
        model_name.remove_prefix(slash + 1);
    }
    return model_name.size() > 3 && (model_name[0] == 'd' || model_name[0] == 'D') && model_name[1] == '0' &&
           model_name[2] == '1';
}

std::vector<CCPoly> Extract(const mgCVisualMDT &visual, float (*to_model)[4], float min_y) {
    std::vector<CCPoly> polys;
    if (!visual.vertex || visual.vertex_num <= 0) {
        return polys;
    }
    for (auto *group = visual.face_group; group; group = group->next) {
        for (auto *face = group->face; face; face = face->next) {
            if (!face->index || face->index_stride <= 0 || face->vertex_num < 3) {
                continue;
            }
            // Water and other see-through surfaces never stop the camera.
            if (face->material >= 0 && face->material < visual.material_num && visual.material &&
                visual.material[face->material].diffuse[3] < 0.99f) {
                continue;
            }
            const int prim = face->type & MG_FACE_PRIM_MASK;
            int       count = 0;
            if (prim == MG_PRIM_TRIANGLE) {
                count = face->vertex_num / 3;
            } else if (prim == MG_PRIM_TRIANGLE_STRIP || prim == MG_PRIM_TRIANGLE_FAN) {
                count = face->vertex_num - 2;
            } else {
                continue;
            }
            for (int triangle = 0; triangle < count; ++triangle) {
                int corners[3];
                if (prim == MG_PRIM_TRIANGLE) {
                    corners[0] = triangle * 3, corners[1] = triangle * 3 + 1, corners[2] = triangle * 3 + 2;
                } else if (prim == MG_PRIM_TRIANGLE_STRIP) {
                    corners[0] = triangle, corners[1] = triangle + 1, corners[2] = triangle + 2;
                } else {
                    corners[0] = 0, corners[1] = triangle + 1, corners[2] = triangle + 2;
                }
                CCPoly poly{};
                float  lowest = INFINITY;
                bool   valid = true;
                for (int corner = 0; corner < 3 && valid; ++corner) {
                    const int index = face->index[corners[corner] * face->index_stride];
                    if (index < 0 || index >= visual.vertex_num) {
                        valid = false;
                        break;
                    }
                    std::memcpy(poly.vertex[corner], visual.vertex[index], sizeof(sceVu0FVECTOR));
                    poly.vertex[corner][3] = 1.0f;
                    float model[4];
                    if (to_model) {
                        Apply(to_model, poly.vertex[corner], model);
                    } else {
                        std::memcpy(model, poly.vertex[corner], sizeof(model));
                    }
                    if (!std::isfinite(model[0]) || !std::isfinite(model[1]) || !std::isfinite(model[2])) {
                        valid = false;
                    }
                    lowest = std::min(lowest, model[1]);
                }
                if (!valid || !(lowest >= min_y)) {
                    continue;
                }
                mgPlaneNormal(poly.normal, poly.vertex[0], poly.vertex[1], poly.vertex[2]);
                polys.push_back(poly);
            }
        }
    }
    return polys;
}

void Note(mgCFrame *root, std::string_view model_name) {
    if (!root) {
        return;
    }
    Models().erase(root);
    if (!Applies(model_name) || root->frame_num <= 0 || !root->frame_list) {
        return;
    }
    Model model{.frame_num = root->frame_num, .nodes = {}};
    for (int index = 0; index < root->frame_num; ++index) {
        mgCFrame *frame = root->frame_list[index];
        if (!frame || !frame->visual) {
            continue;
        }
        float to_model[4][4];
        frame->GetLWMatrix(to_model);
        auto polys = Extract(*static_cast<mgCVisualMDT *>(frame->visual), to_model, kMinHeight);
        if (!polys.empty()) {
            model.nodes.push_back({.index = index, .frame = frame, .polys = std::move(polys)});
        }
    }
    if (!model.nodes.empty()) {
        Models().emplace(root, std::move(model));
    }
}

int Collect(CMapParts *const *parts, int count, mgVu0FBOX &box, CCPoly *out, int capacity) {
    if (Models().empty() || count <= 0) {
        return 0;
    }
    if (!parts || !out || capacity <= 0) {
        return -1;
    }
    int total = 0;
    for (int p = 0; p < count; ++p) {
        CMapParts *part = parts[p];
        if (!part || !part->GetShow()) {
            continue;
        }
        part->UpDatePosition();
        for (auto *node = part->piece_list; node; node = node->next) {
            CMapPiece *piece = &node->data;
            mgCFrame  *root = piece->frame;
            if (!root || piece->type != MDS_TYPE_MODEL || root->parent != nullptr || !piece->GetShow()) {
                continue;
            }
            const auto found = Models().find(root);
            if (found == Models().end() || found->second.frame_num != root->frame_num) {
                continue;
            }
            root->SetReference(&part->frame);
            piece->UpDatePosition();
            bool full = false;
            for (const auto &entry : found->second.nodes) {
                if (entry.index >= root->frame_num || root->frame_list[entry.index] != entry.frame) {
                    continue;
                }
                float world[4][4];
                entry.frame->GetLWMatrix(world);
                for (const auto &local : entry.polys) {
                    CCPoly poly = local;
                    for (int corner = 0; corner < 3; ++corner) {
                        Apply(world, local.vertex[corner], poly.vertex[corner]);
                    }
                    if (!Overlaps(poly, box)) {
                        continue;
                    }
                    if (total >= capacity) {
                        full = true;
                        break;
                    }
                    mgPlaneNormal(poly.normal, poly.vertex[0], poly.vertex[1], poly.vertex[2]);
                    out[total++] = poly;
                }
                if (full) {
                    break;
                }
            }
            root->DeleteReference();
            if (full) {
                return -1;
            }
        }
    }
    return total;
}

void Reset() { Models().clear(); }

std::size_t RecordedModels() { return Models().size(); }

} // namespace camera_overhead
