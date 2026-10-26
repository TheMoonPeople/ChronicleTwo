#include <gtest/gtest.h>

#include <vector>

#include "camera_overhead.hpp"
#include "common.h"
#include "mg_drawprim.hpp"
#include "mg_visual.hpp"
#include "mglib.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"

namespace {

// One overhead pipe triangle (y 68..124), one floor triangle (y 0) and one wall triangle reaching from the
// floor to the ceiling, drawn as a triangle list.
struct Fixture {
    sceVu0FVECTOR vertex[9] = {
        {0, 68, 0, 1},  {10, 124, 0, 1}, {0, 124, 10, 1}, // pipe
        {0, 0, 0, 1},   {10, 0, 0, 1},   {0, 0, 10, 1},   // floor
        {0, 0, 20, 1},  {0, 340, 20, 1}, {10, 340, 20, 1} // wall
    };
    int          index[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    mgMaterial   material[2]{};
    mgCFace      face{};
    mgFACE_GROUP group{};
    mgCVisualMDT visual;

    Fixture() {
        material[0].diffuse[3] = 1.0f;
        material[1].diffuse[3] = 0.5f;
        face.type = MG_PRIM_TRIANGLE;
        face.index_stride = 1;
        face.vertex_num = 9;
        face.index_num = 9;
        face.index = index;
        face.material = 0;
        group.face = &face;
        visual.vertex = vertex;
        visual.vertex_num = 9;
        visual.material = material;
        visual.material_num = 2;
        visual.face_group = &group;
    }
};

TEST(CameraOverhead, AppliesToEverySewerFloorOnly) {
    EXPECT_TRUE(camera_overhead::Applies("d01w06_2-m.gltf"));
    EXPECT_TRUE(camera_overhead::Applies("map/d/d01/f09/d01d25_2-m.gltf"));
    EXPECT_FALSE(camera_overhead::Applies("d02w06_2-m.gltf"));
    EXPECT_FALSE(camera_overhead::Applies("t01house-m.gltf"));
    EXPECT_FALSE(camera_overhead::Applies("d01"));
}

TEST(CameraOverhead, TakesOnlyTrianglesWhollyOverhead) {
    Fixture fixture;
    const auto polys = camera_overhead::Extract(fixture.visual, nullptr, camera_overhead::kMinHeight);
    ASSERT_EQ(polys.size(), 1u);
    EXPECT_FLOAT_EQ(polys[0].vertex[0][1], 68.0f);
    EXPECT_FLOAT_EQ(polys[0].vertex[1][1], 124.0f);
    // The normal is a real plane normal, so the camera's ray and distance tests can use it.
    const float *n = polys[0].normal;
    EXPECT_GT(n[0] * n[0] + n[1] * n[1] + n[2] * n[2], 0.0f);
}

TEST(CameraOverhead, ModelSpaceDecidesHeight) {
    Fixture fixture;
    // A node that sits 100 lower in its model puts the pipe at -32..24: under the floor line, so not taken;
    // corners stay in the node's own space.
    float lower[4][4] = {
        {1, 0,    0, 0},
        {0, 1,    0, 0},
        {0, 0,    1, 0},
        {0, -100, 0, 1}
    };
    EXPECT_TRUE(camera_overhead::Extract(fixture.visual, lower, camera_overhead::kMinHeight).empty());
    float higher[4][4] = {
        {1, 0,   0, 0},
        {0, 1,   0, 0},
        {0, 0,   1, 0},
        {0, 100, 0, 1}
    };
    const auto polys = camera_overhead::Extract(fixture.visual, higher, camera_overhead::kMinHeight);
    // Raised 100, the floor triangle (now y 100) counts too; the wall still starts at the floor line + 100.
    ASSERT_EQ(polys.size(), 3u);
    EXPECT_FLOAT_EQ(polys[0].vertex[0][1], 68.0f);
}

TEST(CameraOverhead, SkipsSeeThroughMaterials) {
    Fixture fixture;
    fixture.face.material = 1;
    EXPECT_TRUE(camera_overhead::Extract(fixture.visual, nullptr, camera_overhead::kMinHeight).empty());
}

TEST(CameraOverhead, ReadsStripsAndRejectsBadIndices) {
    Fixture fixture;
    int strip[4] = {0, 1, 2, 1};
    fixture.face.type = MG_PRIM_TRIANGLE_STRIP;
    fixture.face.index = strip;
    fixture.face.vertex_num = 4;
    fixture.face.index_num = 4;
    EXPECT_EQ(camera_overhead::Extract(fixture.visual, nullptr, camera_overhead::kMinHeight).size(), 2u);
    int bad[3] = {0, 1, 99};
    fixture.face.type = MG_PRIM_TRIANGLE;
    fixture.face.index = bad;
    fixture.face.vertex_num = 3;
    fixture.face.index_num = 3;
    EXPECT_TRUE(camera_overhead::Extract(fixture.visual, nullptr, camera_overhead::kMinHeight).empty());
}

TEST(CameraOverhead, CollectsNothingWithoutRecordedModels) {
    camera_overhead::Reset();
    camera_overhead::Note(nullptr, "d01w06_2-m.gltf");
    EXPECT_EQ(camera_overhead::RecordedModels(), 0u);
    mgVu0FBOX box{};
    CCPoly    out[4];
    EXPECT_EQ(camera_overhead::Collect(nullptr, 0, box, out, 4), 0);
}

TEST(CameraOverhead, SettingDefaultsOn) {
    EXPECT_TRUE(Config{}.rea_camera_collide_all);
    Config config;
    config.rea_camera_collide_all = false;
    EXPECT_EQ(ConfigParse(ConfigSerialize(config)), config);
    // 0.0.0.35a: the old separate key still loads and no longer changes anything.
    EXPECT_EQ(ConfigParse(R"({"game":{"rea_camera_hits_pipes":false}})"), Config{});
    EXPECT_EQ(ConfigSerialize(Config{}).find("rea_camera_hits_pipes"), std::string::npos);
}

} // namespace
