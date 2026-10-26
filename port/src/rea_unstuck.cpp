// REA 0.0.0.35a: Options UNSTUCK, and the jump that climbs out of the sewer water channel (Rick, Oct 25).
#include "common.h"
#include "rea_unstuck.hpp"

#include "collision.hpp"
#include "dng_event.hpp"
#include "dng_main.hpp"
#include "gameutil.hpp"
#include "mainloop.hpp"
#include "map.hpp"
#include "mapparts.hpp"
#include "log/log.hpp"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {

bool Walkable(const CCPoly &p) {
    return p.normal[1] > 0.7f && p.area_kind != COL_AREA_WATER && p.area_kind != COL_AREA_FISHING_WATER &&
           p.area_kind != COL_AREA_NO_PLACE;
}

// Highest walkable floor at (x, z) between bottom and top.
bool GroundAt(CMap *map, float x, float z, float top, float bottom, float *out) {
    static CCPoly polys[128];
    mgVu0FBOX     box;
    box.min[0] = x - 24.0f; box.max[0] = x + 24.0f;
    box.min[1] = bottom - 10.0f; box.max[1] = top + 10.0f;
    box.min[2] = z - 24.0f; box.max[2] = z + 24.0f;
    box.min[3] = box.max[3] = 1.0f;
    const int count = map->GetColPoly(polys, box, 128);
    if (count <= 0) {
        return false;
    }
    float from[4] = {x, top, z, 1.0f};
    float to[4] = {x, bottom, z, 1.0f};
    int   hit_polys[32];
    float hit_points[32][4];
    const int hits = CheckHits(polys, count, from, to, 32, hit_polys, hit_points, 0, 0);
    bool found = false;
    for (int i = 0; i < hits; ++i) {
        if (Walkable(polys[hit_polys[i]]) && (!found || hit_points[i][1] > out[1])) {
            out[0] = x; out[1] = hit_points[i][1]; out[2] = z; out[3] = 1.0f;
            found = true;
        }
    }
    return found;
}

float Dist2(const float *a, const float *b) {
    const float dx = a[0] - b[0], dz = a[2] - b[2];
    return dx * dx + dz * dz;
}

bool DungeonSpot(const float *player, float *out) {
    CMap *map = DngMainScene ? DngMainScene->GetMap(DngMainScene->active_map) : nullptr;
    int   num = 0;
    CMapParts *parts = map ? map->GetPlacPartsTable(&num) : nullptr;
    if (parts == nullptr) {
        return false;
    }
    std::vector<std::pair<float, CMapParts *>> order;
    for (CMapParts *p = parts; p->name[0] != 0; ++p) {
        float c[4];
        p->GetPosition(c);
        order.emplace_back(Dist2(c, player), p);
    }
    std::sort(order.begin(), order.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    for (std::size_t n = 0; n < order.size() && n < 12; ++n) {
        float c[4];
        order[n].second->GetPosition(c);
        const float top = std::max(c[1], player[1]) + 300.0f;
        for (float r = 0.0f; r <= 160.0f; r += 40.0f) {
            for (int a = 0; a < (r == 0.0f ? 1 : 8); ++a) {
                const float ang = a * 0.785398f;
                if (GroundAt(map, c[0] + r * std::sin(ang), c[2] + r * std::cos(ang), top, c[1] - 500.0f, out) &&
                    CheckObjectPutArea(out) != 0) {
                    return true;
                }
            }
        }
    }
    return SearchMapFlatPosition(out, &AutoMapGen) != 0;
}

bool TownSpot(CMap *map, const float *player, float *out) {
    for (float r = 40.0f; r <= 480.0f; r += 40.0f) {
        for (int a = 0; a < 12; ++a) {
            const float ang = a * 0.523599f;
            if (GroundAt(map, player[0] + r * std::sin(ang), player[2] + r * std::cos(ang), player[1] + 40.0f,
                         player[1] - 300.0f, out)) {
                return true;
            }
        }
    }
    return false;
}

} // namespace

bool ReaUnstuck(bool dungeon) {
    float at[4] = {};
    float to[4] = {};
    if (dungeon) {
        if (MainChara__2 == nullptr) return false;
        MainChara__2->GetPosition(at);
        if (!DungeonSpot(at, to)) return false;
        to[1] += 2.0f;
        MainChara__2->SetPosition(to);
    } else {
        CScene *scene = GetMainScene();
        CMap   *map = scene ? scene->GetMap(scene->active_map) : nullptr;
        CCharacter2 *chara = scene ? scene->GetCharacter(scene->player_chara) : nullptr;
        if (map == nullptr || chara == nullptr) return false;
        chara->GetPosition(at);
        if (!TownSpot(map, at, to)) return false;
        to[1] += 2.0f;
        chara->SetPosition(to);
    }
    CT_LOG_INFO(Dungeon, "rea: unstuck ({:.0f},{:.0f},{:.0f}) -> ({:.0f},{:.0f},{:.0f})", at[0], at[1], at[2], to[0], to[1], to[2]);
    return true;
}

float ReaClimbVyFor(float height) {
    // Apex of vy under 0.5/frame gravity ~= vy^2; clear the ledge by 12 units.
    return std::min(11.0f, std::sqrt(std::max(height + 12.0f, 0.0f)) + 0.5f);
}

float ReaJumpClimbVy(const float *pos, float yaw) {
    CMap *map = DngMainScene ? DngMainScene->GetMap(DngMainScene->active_map) : nullptr;
    if (map == nullptr) return 0.0f;
    float best = 0.0f;
    for (float d = 24.0f; d <= 72.0f; d += 24.0f) {
        float g[4];
        if (GroundAt(map, pos[0] + d * std::sin(yaw), pos[2] + d * std::cos(yaw), pos[1] + 95.0f, pos[1] + 30.0f, g)) {
            best = std::max(best, g[1] - pos[1]);
        }
    }
    return best > 0.0f ? ReaClimbVyFor(best) : 0.0f;
}
