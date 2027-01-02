#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>

#include "startup/screens.hpp"

namespace fs = std::filesystem;
using namespace startup;

namespace {

constexpr Area kView{.w = 512.0f, .h = 480.0f};

/**
 * Reads the red channel at a place in the menus' space.
 */
int Red(const Canvas &canvas, float x, float y) {
    const int column = static_cast<int>(x / kView.w * static_cast<float>(canvas.Width()));
    const int row = static_cast<int>(y / kView.h * static_cast<float>(canvas.Height()));
    return canvas.Pixels()[(static_cast<std::size_t>(row) * canvas.Width() + column) * 4];
}

/**
 * Makes an image of one colour.
 */
Art Solid(std::uint8_t level, std::uint8_t alpha) {
    Art art{.width = 8, .height = 8};
    for (int i = 0; i < 64; ++i) {
        art.rgba.insert(art.rgba.end(), {level, level, level, alpha});
    }
    return art;
}

/**
 * Gives each test a folder standing for a disc.
 */
class StartupDisc : public testing::Test {
protected:
    void SetUp() override {
        folder = fs::temp_directory_path() / ("startup_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        fs::create_directories(folder);
    }

    void TearDown() override {
        std::error_code error;
        fs::remove_all(folder, error);
    }

    void Touch(const char *name) const { std::ofstream(folder / name) << "x"; }

    fs::path folder;
};

} // namespace

TEST(StartupCanvas, SpriteBlendsInsideItsAreaOnly) {
    Canvas canvas(512, 480, kView);
    canvas.Sprite(Solid(200, 255), {.x = 100.0f, .y = 100.0f, .w = 50.0f, .h = 50.0f}, {.x = 0.0f, .y = 0.0f, .w = 8.0f, .h = 8.0f});
    EXPECT_EQ(Red(canvas, 125.0f, 125.0f), 200);
    EXPECT_EQ(Red(canvas, 99.0f, 125.0f), 0);
    EXPECT_EQ(Red(canvas, 151.0f, 125.0f), 0);
    canvas.Sprite(Solid(0, 128), {.x = 100.0f, .y = 100.0f, .w = 50.0f, .h = 50.0f}, {.x = 0.0f, .y = 0.0f, .w = 8.0f, .h = 8.0f});
    EXPECT_NEAR(Red(canvas, 125.0f, 125.0f), 100, 1);
}

TEST(StartupCanvas, BackdropCoversAWideWindow) {
    Canvas canvas(1706, 960, {.x = -85.3f, .w = 682.6f, .h = 480.0f});
    canvas.Backdrop(Solid(90, 255), {.x = 0.0f, .y = 0.0f, .w = 8.0f, .h = 8.0f});
    const auto &pixels = canvas.Pixels();
    for (std::size_t i = 0; i < pixels.size(); i += 4) {
        ASSERT_EQ(pixels[i], 90) << "pixel " << i / 4;
    }
}

TEST(StartupCanvas, WrappedTextFitsAndMarksWhatItLeavesOut) {
    const auto lines = WrapText("one two three four five six seven eight nine ten", 90.0f, 16.0f, 2);
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_LE(TextWidth(lines[0], 16.0f), 90.0f);
    EXPECT_TRUE(lines[1].ends_with("..."));
    EXPECT_TRUE(WrapText("", 90.0f, 16.0f, 2).empty());
}

TEST(StartupScreens, ProgressBarFollowsTheFraction) {
    Art panel = Solid(0, 0);
    panel.width = 128;
    panel.height = 128;
    panel.rgba.assign(std::size_t{128} * 128 * 4, 0);
    // Only the bar's cell is opaque.
    for (int y = 1; y < 11; ++y) {
        for (int x = 109; x < 115; ++x) {
            std::fill_n(&panel.rgba[(static_cast<std::size_t>(y) * 128 + x) * 4], 4, std::uint8_t{255});
        }
    }
    const auto lit = [&](float fraction) {
        Canvas canvas(512, 480, kView);
        DrawProgress(canvas, panel, "", "", fraction, "");
        const auto &pixels = canvas.Pixels();
        return std::ranges::count(pixels, std::uint8_t{255}) - static_cast<std::ptrdiff_t>(pixels.size() / 4);
    };
    EXPECT_EQ(lit(0.0f), 0);
    EXPECT_NEAR(static_cast<double>(lit(0.5f)) / static_cast<double>(lit(1.0f)), 0.5, 0.01);
    EXPECT_EQ(lit(1.0f), lit(2.0f));
}

TEST(StartupScreens, ExtractionLeavesThePaintingClearAndDropsTheEllipsis) {
    Art sheet{.width = 256, .height = 256};
    for (int i = 0; i < 256 * 256; ++i) {
        sheet.rgba.insert(sheet.rgba.end(), {0, 0, 0, 255});
    }
    const SetupArt art{.menu = sheet, .panel = sheet};
    const auto     draw = [&](std::string_view stage) {
        Canvas canvas(512, 480, kView);
        canvas.Fill(kView, 1.0f, 1.0f);
        DrawExtraction(canvas, art, stage, 0.5f);
        return canvas;
    };
    const Canvas canvas = draw("Converting audio\u2026");
    EXPECT_EQ(canvas.Pixels(), draw("Converting audio").Pixels());
    EXPECT_EQ(Red(canvas, 256.0f, 426.0f), 255);
    EXPECT_EQ(Red(canvas, 64.0f, 448.0f), 255);
    EXPECT_EQ(Red(canvas, 448.0f, 448.0f), 255);
    EXPECT_LT(Red(canvas, 256.0f, 430.0f), 255);
}

TEST_F(StartupDisc, LoneImageStandsForItsFolder) {
    Touch("Game (PAL).ISO");
    EXPECT_EQ(DiscSource(folder), folder / "Game (PAL).ISO");
    Touch("Other.iso");
    EXPECT_EQ(DiscSource(folder), folder);
}

TEST_F(StartupDisc, DiscFilesWinOverAnImageBesideThem) {
    Touch("Game.iso");
    Touch("data.dat");
    EXPECT_EQ(DiscSource(folder), folder);
}

TEST_F(StartupDisc, ImageIsTakenAndAMissingPathIsNot) {
    Touch("Game.iso");
    EXPECT_EQ(DiscSource(folder / "Game.iso"), folder / "Game.iso");
    EXPECT_FALSE(DiscSource(folder / "absent"));
}
