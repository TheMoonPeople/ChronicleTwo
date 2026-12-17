#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <filesystem>

#include "automap.hpp"
#include "dungeon_minimap.hpp"
#include "mglib.hpp"
#include "platform/config.hpp"
#include "platform/paths.hpp"

namespace {

constexpr ConfigMinimapSize kSizes[] = {ConfigMinimapSize::Small, ConfigMinimapSize::Medium, ConfigMinimapSize::Large};

} // namespace

TEST(DungeonMinimap, DefaultsKeepTheRetailMap) {
    const Config   config;
    CMiniMapSymbol map;
    map.x = 436;
    map.y = 144;
    map.w = 112;
    map.h = 112;
    EXPECT_EQ(config.minimap_position, ConfigMinimapPosition::Original);
    EXPECT_FALSE(PlaceCornerMinimap(map, config));
    EXPECT_EQ(map.corner, 0);
    EXPECT_EQ(map.x, 436);
    EXPECT_EQ(map.y, 144);
    EXPECT_EQ(map.ClipLeft(), 436 - 56);
    EXPECT_EQ(map.ClipTop(), 144 - 56);
}

TEST(DungeonMinimap, PanelsKeepTheSameMarginInBothBottomCorners) {
    for (const auto size : kSizes) {
        Config config;
        config.minimap_size = size;
        CMiniMapSymbol left;
        config.minimap_position = ConfigMinimapPosition::BottomLeft;
        ASSERT_TRUE(PlaceCornerMinimap(left, config));
        CMiniMapSymbol right;
        config.minimap_position = ConfigMinimapPosition::BottomRight;
        ASSERT_TRUE(PlaceCornerMinimap(right, config));

        EXPECT_EQ(left.corner, -1);
        EXPECT_EQ(right.corner, 1);
        EXPECT_EQ(left.w, left.h);
        EXPECT_EQ(left.w, right.w);
        EXPECT_EQ(left.ClipLeft(), kMinimapMargin);
        EXPECT_EQ(right.ClipLeft() + right.w, mgScreenWidth - kMinimapMargin);
        EXPECT_EQ(left.ClipTop() + left.h, mgScreenHeight - kMinimapMargin);
        EXPECT_EQ(right.ClipTop(), left.ClipTop());
    }
}

// Tiles and symbols are drawn from the top left of a 16-pixel cell at x, y, so the player stands 8 pixels further in.
TEST(DungeonMinimap, ThePlayerStandsInTheMiddleOfThePanel) {
    for (const auto size : kSizes) {
        Config config;
        config.minimap_position = ConfigMinimapPosition::BottomRight;
        config.minimap_size = size;
        CMiniMapSymbol map;
        ASSERT_TRUE(PlaceCornerMinimap(map, config));
        EXPECT_EQ(map.ClipLeft() + map.w / 2, map.x + 8);
        EXPECT_EQ(map.ClipTop() + map.h / 2, map.y + 8);
    }
}

TEST(DungeonMinimap, SizesGrow) {
    int previous = 0;
    for (const auto size : kSizes) {
        Config config;
        config.minimap_position = ConfigMinimapPosition::BottomLeft;
        config.minimap_size = size;
        CMiniMapSymbol map;
        ASSERT_TRUE(PlaceCornerMinimap(map, config));
        EXPECT_GT(map.w, previous);
        previous = map.w;
    }
}

TEST(DungeonMinimap, ReturningToOriginalReleasesTheCorner) {
    Config config;
    config.minimap_position = ConfigMinimapPosition::BottomLeft;
    CMiniMapSymbol map;
    ASSERT_TRUE(PlaceCornerMinimap(map, config));
    EXPECT_EQ(map.large, 0);
    config.minimap_position = ConfigMinimapPosition::Original;
    EXPECT_FALSE(PlaceCornerMinimap(map, config));
    EXPECT_EQ(map.corner, 0);
}

TEST(DungeonMinimap, SettingsSurviveTheConfigFile) {
    for (const auto position : {ConfigMinimapPosition::Original, ConfigMinimapPosition::BottomLeft, ConfigMinimapPosition::BottomRight}) {
        for (const auto size : kSizes) {
            Config config;
            config.minimap_position = position;
            config.minimap_size = size;
            config.minimap_background = 75;
            config.minimap_mode = ConfigMinimapMode::Follow;
            config.minimap_zoom = 25;
            config.minimap_icons = ConfigMinimapIcons::Original;
            config.minimap_frame = ConfigMinimapFrame::Thin;
            config.minimap_key = "N";
            EXPECT_EQ(ConfigParse(ConfigSerialize(config)), config);
        }
    }
}

TEST(DungeonMinimap, InvalidSettingsKeepTheDefaults) {
    EXPECT_EQ(ConfigParse(R"({"game": {"minimap_position": "top", "minimap_size": 2, "minimap_background": 101}})"), Config{});
    EXPECT_EQ(ConfigParse(R"({"game": {"minimap_background": -1}})"), Config{});
    EXPECT_EQ(ConfigParse(R"({"game": {"minimap_background": 0}})").minimap_background, 0);
}

TEST(DungeonMinimap, InvalidModeZoomFrameAndKeyKeepTheDefaults) {
    EXPECT_EQ(ConfigParse(R"({"game": {"minimap_mode": "radar", "minimap_icons": "round", "minimap_zoom": 10, "minimap_frame": 1, "minimap_key": "NoSuchKey"}})"), Config{});
    EXPECT_TRUE(ConfigParse(R"({"game": {"minimap_key": ""}})").minimap_key.empty());
}

TEST(DungeonMinimap, TheViewKeepsRetailsDirectionsAndScale) {
    MinimapView view{
        .middle = {.x = 100, .y = 200},
        .world_x = 640,
        .world_z = 320,
        .cell_w = 320,
        .cell_d = 320
    };
    const auto middle = view.Project(640, 320);
    EXPECT_FLOAT_EQ(middle.x, 100);
    EXPECT_FLOAT_EQ(middle.y, 200);
    const auto next = view.Project(960, 640);
    EXPECT_FLOAT_EQ(next.x, 116);
    EXPECT_FLOAT_EQ(next.y, 216);
    view.scale = 2;
    EXPECT_FLOAT_EQ(view.Project(960, 320).x, 132);
}

TEST(DungeonMinimap, ZoomShrinksAWholeFloorsPanelTowardsTheCorner) {
    const auto place = [](ConfigMinimapMode mode, ConfigMinimapPosition position, int zoom) {
        Config config;
        config.minimap_position = position;
        config.minimap_size = ConfigMinimapSize::Large;
        config.minimap_mode = mode;
        config.minimap_zoom = zoom;
        CMiniMapSymbol map;
        EXPECT_TRUE(PlaceCornerMinimap(map, config));
        return std::array{map.ClipLeft(), map.ClipTop(), static_cast<int>(map.w)};
    };
    for (const auto position : {ConfigMinimapPosition::BottomLeft, ConfigMinimapPosition::BottomRight}) {
        const auto full = place(ConfigMinimapMode::FullFloor, position, 100);
        EXPECT_EQ(place(ConfigMinimapMode::FullFloor, position, 200), full);
        for (const int zoom : {25, 50, 75}) {
            const auto small = place(ConfigMinimapMode::FullFloor, position, zoom);
            EXPECT_EQ(small[2], full[2] * zoom / 100);
            EXPECT_EQ(small[1] + small[2], full[1] + full[2]);
            if (position == ConfigMinimapPosition::BottomLeft) {
                EXPECT_EQ(small[0], full[0]);
            } else {
                EXPECT_EQ(small[0] + small[2], full[0] + full[2]);
            }
            EXPECT_EQ(place(ConfigMinimapMode::Follow, position, zoom), full);
        }
    }
}

TEST(DungeonMinimap, SymbolsShrinkLessThanTheMap) {
    float previous = 0;
    for (const float scale : {0.25f, 0.5f, 0.75f, 1.0f, 1.35f}) {
        const float size = MinimapSymbolScale({.scale = scale});
        EXPECT_GT(size, previous);
        EXPECT_GE(size, scale - 0.001f);
        previous = size;
    }
    EXPECT_FLOAT_EQ(MinimapSymbolScale({.scale = 4.0f}), 1.35f);
}

TEST(DungeonMinimap, AWholeFloorStaysInsideThePanel) {
    for (const float cells : {1.0f, 6.0f, 14.0f, 20.0f, 30.0f}) {
        for (const float side : {96.0f, 128.0f, 176.0f}) {
            MinimapView view{.cell_w = 320, .cell_d = 160};
            view.Fit(320, 160, 320 * cells, 160 * std::ceil(cells / 2), side);
            const float half = kMinimapTile / 2 * view.scale;
            EXPECT_GE(view.Project(320, 160).x - half, -side / 2);
            EXPECT_GE(view.Project(320, 160).y - half, -side / 2);
            EXPECT_LE(view.Project(320 * cells, 160).x + half, side / 2);
            EXPECT_LE(view.scale, 2.0f);
        }
    }
}

TEST(DungeonMinimap, TheKeyStepsThroughTheModesThenHidesTheMap) {
    const auto previous_root = PathsSaveRoot();
    const auto root = std::filesystem::temp_directory_path() / "chronicletwo-minimap-key-test";
    std::filesystem::create_directories(root / "save");
    PathsSetSaveRoot(root / "save");
    const Config before = ConfigGet();
    Config       config = before;
    config.minimap_mode = ConfigMinimapMode::Follow;
    ConfigChange(config);
    StepCornerMinimap();
    EXPECT_EQ(ConfigGet().minimap_mode, ConfigMinimapMode::FullFloor);
    EXPECT_FALSE(CornerMinimapHidden());
    StepCornerMinimap();
    EXPECT_TRUE(CornerMinimapHidden());
    StepCornerMinimap();
    EXPECT_FALSE(CornerMinimapHidden());
    EXPECT_EQ(ConfigGet().minimap_mode, ConfigMinimapMode::Follow);
    ConfigChange(before);
    PathsSetSaveRoot(previous_root);
    std::filesystem::remove_all(root);
}
