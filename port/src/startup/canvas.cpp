#include "startup/canvas.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>

#include "font.hpp"
#include "log/log.hpp"
#include "platform/datapacks.hpp"
#include "platform/paths.hpp"
#include "platform/ttffont.hpp"

namespace startup {
namespace {

// The shipped textures have four pixels per texel of the game's.
constexpr float kArtScale = 4.0f;
// The menus' units are 512x480 on a 4:3 screen, so a unit is 5/4 as wide as it is tall.
constexpr float kUnitAspect = 1.25f;
// Width of the lettering relative to the typeface's own, as the menus condense it.
constexpr float kCondense = 0.92f;
constexpr float kShadow = 1.2f;
constexpr float kTextLight = 0.88f;

/**
 * Reads the next character of UTF-8 text, with the punctuation the game's typeface lacks replaced.
 */
char32_t NextCharacter(std::string_view &text) {
    const auto lead = static_cast<unsigned char>(text.front());
    text.remove_prefix(1);
    int      tail = 0;
    char32_t ch = lead;
    if (lead >= 0xF0) {
        tail = 3;
        ch = lead & 0x07u;
    } else if (lead >= 0xE0) {
        tail = 2;
        ch = lead & 0x0Fu;
    } else if (lead >= 0xC0) {
        tail = 1;
        ch = lead & 0x1Fu;
    }
    for (; tail > 0 && !text.empty(); --tail) {
        ch = (ch << 6) | (static_cast<unsigned char>(text.front()) & 0x3Fu);
        text.remove_prefix(1);
    }
    return ch == U'—' || ch == U'–' ? U'-' : ch;
}

/**
 * Gives a character's advance in ems, with a space's stand-in for one the typeface lacks.
 */
float Advance(const ttffont::Face &face, char32_t ch) {
    float em = 0.0f;
    return face.GetAdvance(ch, em) ? em : 0.3f;
}

/**
 * Mixes a colour channel towards a value by a coverage from 0 to 1.
 */
std::uint8_t Mix(std::uint8_t below, float above, float cover) {
    const auto value = static_cast<float>(below);
    return static_cast<std::uint8_t>(std::clamp(value + (above - value) * cover + 0.5f, 0.0f, 255.0f));
}

} // namespace

Art LoadArt(std::string_view name) {
    const auto    directory = PathsExecutable().parent_path() / "textures";
    std::ifstream file(directory / "textures.json");
    const auto    index = nlohmann::json::parse(file, nullptr, false);
    if (!index.is_object()) {
        return {};
    }
    for (const auto &[image, names] : index.items()) {
        if (!std::ranges::contains(names, nlohmann::json(name))) {
            continue;
        }
        std::vector<std::uint8_t> bytes;
        std::uint32_t             width = 0;
        std::uint32_t             height = 0;
        std::string               error = "cannot read the file";
        Art                       art{.scale = kArtScale};
        if (!datapacks::ReadFileBytes(directory / image, bytes) || !datapacks::DecodePng(bytes, width, height, art.rgba, error)) {
            CT_LOG_WARN(Gfx, "startup: {}: {}", image, error);
            return {};
        }
        art.width = static_cast<int>(width);
        art.height = static_cast<int>(height);
        return art;
    }
    return {};
}

Canvas::Canvas(int pixel_width, int pixel_height, const Area &shown) : width(pixel_width), height(pixel_height), view(shown), rgba(static_cast<std::size_t>(pixel_width) * pixel_height * 4, 0) {
    for (std::size_t i = 3; i < rgba.size(); i += 4) {
        rgba[i] = 255;
    }
}

void Canvas::Fill(const Area &dest, float level, float alpha) {
    const int left = std::clamp(static_cast<int>(std::lround((dest.x - view.x) * ScaleX())), 0, width);
    const int right = std::clamp(static_cast<int>(std::lround((dest.x + dest.w - view.x) * ScaleX())), 0, width);
    const int top = std::clamp(static_cast<int>(std::lround((dest.y - view.y) * ScaleY())), 0, height);
    const int bottom = std::clamp(static_cast<int>(std::lround((dest.y + dest.h - view.y) * ScaleY())), 0, height);
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            std::uint8_t *pixel = &rgba[(static_cast<std::size_t>(y) * width + x) * 4];
            for (int channel = 0; channel < 3; ++channel) {
                pixel[channel] = Mix(pixel[channel], level * 255.0f, alpha);
            }
        }
    }
}

void Canvas::Sprite(const Art &art, const Area &dest, const Area &cell, Tint tint) {
    if (art.rgba.empty() || dest.w <= 0.0f || dest.h <= 0.0f) {
        return;
    }
    const float left = (dest.x - view.x) * ScaleX();
    const float top = (dest.y - view.y) * ScaleY();
    const float step_x = cell.w * art.scale / (dest.w * ScaleX());
    const float step_y = cell.h * art.scale / (dest.h * ScaleY());
    // One bilinear tap spans two pixels; a stronger reduction averages several across each pixel drawn.
    const int   taps_x = std::max(1, static_cast<int>(std::ceil(step_x / 2.0f)));
    const int   taps_y = std::max(1, static_cast<int>(std::ceil(step_y / 2.0f)));
    const float low_x = cell.x * art.scale;
    const float low_y = cell.y * art.scale;
    const float high_x = std::min(low_x + cell.w * art.scale, static_cast<float>(art.width)) - 1.0f;
    const float high_y = std::min(low_y + cell.h * art.scale, static_cast<float>(art.height)) - 1.0f;
    const int   first_x = std::max(0, static_cast<int>(std::lround(left)));
    const int   last_x = std::min(width, static_cast<int>(std::lround(left + dest.w * ScaleX())));
    const int   first_y = std::max(0, static_cast<int>(std::lround(top)));
    const int   last_y = std::min(height, static_cast<int>(std::lround(top + dest.h * ScaleY())));
    for (int y = first_y; y < last_y; ++y) {
        for (int x = first_x; x < last_x; ++x) {
            // Colour is weighted by alpha, so a transparent texel's does not bleed into an edge.
            float sum[4] = {};
            for (int j = 0; j < taps_y; ++j) {
                const float v = std::clamp(low_y + (static_cast<float>(y) - top + (static_cast<float>(j) + 0.5f) / static_cast<float>(taps_y)) * step_y - 0.5f, low_y, high_y);
                const int   v0 = static_cast<int>(v);
                const int   v1 = std::min(v0 + 1, static_cast<int>(high_y));
                for (int i = 0; i < taps_x; ++i) {
                    const float u = std::clamp(low_x + (static_cast<float>(x) - left + (static_cast<float>(i) + 0.5f) / static_cast<float>(taps_x)) * step_x - 0.5f, low_x, high_x);
                    const int   u0 = static_cast<int>(u);
                    const int   u1 = std::min(u0 + 1, static_cast<int>(high_x));
                    const float fu = u - static_cast<float>(u0);
                    const float fv = v - static_cast<float>(v0);
                    const auto  tap = [&](int px, int py, float weight) {
                        const std::uint8_t *texel = &art.rgba[(static_cast<std::size_t>(py) * art.width + px) * 4];
                        const float         alpha = static_cast<float>(texel[3]) / 255.0f * weight;
                        sum[0] += static_cast<float>(texel[0]) * alpha;
                        sum[1] += static_cast<float>(texel[1]) * alpha;
                        sum[2] += static_cast<float>(texel[2]) * alpha;
                        sum[3] += alpha;
                    };
                    tap(u0, v0, (1.0f - fu) * (1.0f - fv));
                    tap(u1, v0, fu * (1.0f - fv));
                    tap(u0, v1, (1.0f - fu) * fv);
                    tap(u1, v1, fu * fv);
                }
            }
            if (sum[3] <= 0.0f) {
                continue;
            }
            const float   cover = std::min(sum[3] / static_cast<float>(taps_x * taps_y), 1.0f) * tint.alpha;
            std::uint8_t *pixel = &rgba[(static_cast<std::size_t>(y) * width + x) * 4];
            for (int channel = 0; channel < 3; ++channel) {
                pixel[channel] = Mix(pixel[channel], sum[channel] / sum[3] * tint.light, cover);
            }
        }
    }
}

void Canvas::Frame(const Art &art, const Area &dest, const Area &cell, const Area &edge, Tint tint) {
    const float columns[][2] = {
        {dest.x,                   edge.x                  },
        {dest.x + edge.x,          dest.w - edge.x - edge.w},
        {dest.x + dest.w - edge.w, edge.w                  }
    };
    const float rows[][2] = {
        {dest.y,                   edge.y                  },
        {dest.y + edge.y,          dest.h - edge.y - edge.h},
        {dest.y + dest.h - edge.h, edge.h                  }
    };
    const float us[][2] = {
        {cell.x,                   edge.x                  },
        {cell.x + edge.x,          cell.w - edge.x - edge.w},
        {cell.x + cell.w - edge.w, edge.w                  }
    };
    const float vs[][2] = {
        {cell.y,                   edge.y                  },
        {cell.y + edge.y,          cell.h - edge.y - edge.h},
        {cell.y + cell.h - edge.h, edge.h                  }
    };
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            Sprite(art, {.x = columns[column][0], .y = rows[row][0], .w = columns[column][1], .h = rows[row][1]}, {.x = us[column][0], .y = vs[row][0], .w = us[column][1], .h = vs[row][1]}, tint);
        }
    }
}

void Canvas::Backdrop(const Art &art, const Area &cell, Tint tint) {
    const float grow = std::max(view.w / 512.0f, view.h / 480.0f);
    const float cover_w = 512.0f * grow;
    const float cover_h = 480.0f * grow;
    Sprite(art, {.x = view.x + (view.w - cover_w) / 2.0f, .y = view.y + (view.h - cover_h) / 2.0f, .w = cover_w, .h = cover_h}, cell, tint);
}

void Canvas::Text(std::string_view utf8, float x, float y, float room, float size, Align align, float light) {
    const ttffont::Face *face = dc2::font::FaceOf(dc2::font::Typeface::Message);
    if (face == nullptr) {
        return;
    }
    const float natural = TextWidth(utf8, size);
    const float narrow = natural > room ? room / natural : 1.0f;
    const float drawn = natural * narrow;
    if (align != Align::Left) {
        x += (room - drawn) / (align == Align::Centre ? 2.0f : 1.0f);
    }
    const float em_y = size * ScaleY();
    const float em_x = size / kUnitAspect * kCondense * narrow * ScaleX();
    const auto  draw = [&](float shift, float level, float opacity) {
        float                     pen = (x + shift - view.x) * ScaleX();
        const float               base = (y + size * 0.8f + shift - view.y) * ScaleY();
        std::string_view          rest = utf8;
        std::vector<std::uint8_t> glyph;
        while (!rest.empty()) {
            const char32_t ch = NextCharacter(rest);
            const float    whole_x = std::floor(pen);
            const float    whole_y = std::floor(base);
            int            w = 0;
            int            h = 0;
            int            x0 = 0;
            int            y0 = 0;
            if (ch != U' ' && face->RenderGlyph(ch, em_x, em_y, pen - whole_x, base - whole_y, glyph, w, h, x0, y0)) {
                for (int row = 0; row < h; ++row) {
                    for (int column = 0; column < w; ++column) {
                        const int px = static_cast<int>(whole_x) + x0 + column;
                        const int py = static_cast<int>(whole_y) + y0 + row;
                        if (px < 0 || py < 0 || px >= width || py >= height) {
                            continue;
                        }
                        const float   cover = static_cast<float>(glyph[static_cast<std::size_t>(row) * w + column]) / 255.0f * opacity;
                        std::uint8_t *pixel = &rgba[(static_cast<std::size_t>(py) * width + px) * 4];
                        for (int channel = 0; channel < 3; ++channel) {
                            pixel[channel] = Mix(pixel[channel], level * 255.0f, cover);
                        }
                    }
                }
            }
            pen += Advance(*face, ch) * em_x;
        }
    };
    draw(kShadow, 0.0f, 0.8f);
    draw(0.0f, kTextLight * light, 1.0f);
}

void Canvas::Blend(const Canvas &other, float alpha) {
    const int weight = static_cast<int>(std::lround(std::clamp(alpha, 0.0f, 1.0f) * 256.0f));
    for (std::size_t i = 0; i < rgba.size() && i < other.rgba.size(); ++i) {
        rgba[i] = static_cast<std::uint8_t>((rgba[i] * (256 - weight) + other.rgba[i] * weight) >> 8);
    }
}

float TextWidth(std::string_view utf8, float size) {
    const ttffont::Face *face = dc2::font::FaceOf(dc2::font::Typeface::Message);
    float                ems = 0.0f;
    while (face != nullptr && !utf8.empty()) {
        ems += Advance(*face, NextCharacter(utf8));
    }
    return ems * size / kUnitAspect * kCondense;
}

std::vector<std::string> WrapText(std::string_view utf8, float width, float size, std::size_t max_lines) {
    std::vector<std::string> lines;
    while (!utf8.empty()) {
        const std::size_t end = std::min(utf8.find_first_of(" \n"), utf8.size());
        const std::string word(utf8.substr(0, end));
        utf8.remove_prefix(std::min(end + 1, utf8.size()));
        if (word.empty()) {
            continue;
        }
        if (!lines.empty() && TextWidth(lines.back() + " " + word, size) <= width) {
            lines.back() += " " + word;
        } else if (lines.size() == max_lines) {
            lines.back() += "...";
            break;
        } else {
            lines.push_back(word);
        }
    }
    return lines;
}

} // namespace startup
