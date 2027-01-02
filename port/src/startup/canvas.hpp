#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

/**
 * The screens shown before the game can draw: shader compilation and the extraction of the game's files.
 */
namespace startup {

/**
 * Places something in the menus' 512x480 space, or in the texels of a game texture.
 */
struct Area {
    float x = 0.0f; /**< Left edge. */
    float y = 0.0f; /**< Top edge. */
    float w = 0.0f; /**< Width. */
    float h = 0.0f; /**< Height. */

    bool operator==(const Area &) const = default;
};

/**
 * Holds one decoded image.
 */
struct Art {
    std::vector<std::uint8_t> rgba;         /**< Pixels, rows top to bottom. */
    int                       width = 0;    /**< Width in pixels. */
    int                       height = 0;   /**< Height in pixels. */
    float                     scale = 1.0f; /**< Pixels per texel of the texture the image redraws. */
};

/**
 * Scales a sprite's colour and opacity, each 1 to leave it unchanged.
 */
struct Tint {
    float light = 1.0f; /**< Multiplies the colour. */
    float alpha = 1.0f; /**< Multiplies the opacity. */
};

/**
 * Selects where a line of text sits about its x.
 */
enum class Align {
    Left,
    Centre,
    Right
};

/**
 * Reads the shipped replacement of a game texture, empty where the build has none.
 */
Art LoadArt(std::string_view name);

/**
 * Draws on an image in memory, which needs no game data and no compiled shader.
 */
class Canvas {
public:
    /**
     * Makes a black image of a size in pixels that shows an area of the menus' space.
     */
    Canvas(int pixel_width, int pixel_height, const Area &shown);

    /**
     * Fills an area with a grey level from 0 to 1 at an opacity.
     */
    void Fill(const Area &dest, float level, float alpha);
    /**
     * Draws a cell of an image over an area.
     */
    void Sprite(const Art &art, const Area &dest, const Area &cell, Tint tint = {});
    /**
     * Draws a cell with its corners kept at their size and its middle stretched; edge gives the corners' extent.
     */
    void Frame(const Art &art, const Area &dest, const Area &cell, const Area &edge, Tint tint = {});
    /**
     * Covers the whole view with a 4:3 cell, cropping the axis that overflows.
     */
    void Backdrop(const Art &art, const Area &cell, Tint tint = {});
    /**
     * Draws one line of text with the menus' drop shadow, narrowed to fit the room given.
     */
    void Text(std::string_view utf8, float x, float y, float room, float size, Align align = Align::Left, float light = 1.0f);
    /**
     * Blends another canvas of the same size over this one.
     */
    void Blend(const Canvas &other, float alpha);

    [[nodiscard]] int Width() const { return width; }

    [[nodiscard]] int Height() const { return height; }

    [[nodiscard]] const Area &View() const { return view; }

    [[nodiscard]] const std::vector<std::uint8_t> &Pixels() const { return rgba; }

private:
    [[nodiscard]] float ScaleX() const { return static_cast<float>(width) / view.w; }

    [[nodiscard]] float ScaleY() const { return static_cast<float>(height) / view.h; }

    int                       width;  /**< Width in pixels. */
    int                       height; /**< Height in pixels. */
    Area                      view;   /**< Part of the menus' space the image shows. */
    std::vector<std::uint8_t> rgba;   /**< Pixels, rows top to bottom and always opaque. */
};

/**
 * Measures a line of text at a size, in units of the menus' space.
 */
float TextWidth(std::string_view utf8, float size);
/**
 * Breaks text into lines no wider than a width, ending the last one allowed with an ellipsis if more remains.
 */
std::vector<std::string> WrapText(std::string_view utf8, float width, float size, std::size_t max_lines);

} // namespace startup
