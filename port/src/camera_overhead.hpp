#pragma once

// game.rea_camera_hits_pipes (REA mod, PC port 0.0.0.35): the sewer's overhead pipes, arches and other high
// render-only shapes stop the camera. The Underground Water Channel draws them in its render models (-m) but
// leaves them out of both the camera collision (-c) and the characters' collision (-a), so retail's camera
// passes through them. Only triangles wholly above the floor are taken, and only the camera sees them, so the
// player keeps walking under them.

#include <cstddef>
#include <string_view>
#include <vector>

#include "common.h"
#include "collision.hpp"
#include "mglib.hpp"

class CMapParts;

namespace camera_overhead {

// Lowest corner, in model space above the tile's floor, of a triangle the camera stops at. The pipes the
// player walks under start at 68; floors, walkways and raised platforms stay well below.
inline constexpr float kMinHeight = 60.0f;

// Whether a map model takes part: the Underground Water Channel's pieces (d01*), on every floor.
bool Applies(std::string_view model_name);

// The opaque triangles of one visual whose lowest corner, carried into model space by to_model, is at
// least min_y. Corners stay in the visual's own frame space.
std::vector<CCPoly> Extract(const mgCVisualMDT &visual, float (*to_model)[4], float min_y);

// Called for every frame a map pack loads, so no entry outlives its arena: a sewer model is recorded,
// anything else forgets the address.
void Note(mgCFrame *root, std::string_view model_name);

// Appends the recorded triangles of the shown model pieces of these parts that meet the box, in world
// space. Returns the number written, or -1 when they would fill the capacity.
int Collect(CMapParts *const *parts, int count, mgVu0FBOX &box, CCPoly *out, int capacity);

// Test support.
void        Reset();
std::size_t RecordedModels();

} // namespace camera_overhead
