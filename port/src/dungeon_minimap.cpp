#include "dungeon_minimap.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <numbers>
#include <string>

#include "automap.hpp"
#include "character.hpp"
#include "dng_main.hpp"
#include "mainloop.hpp"
#include "mglib.hpp"
#include "platform/config.hpp"
#include "platform/game_loop_state.hpp"
#include "platform/input.hpp"
#include "prespr.hpp"
#include "scenesnd.hpp"

namespace {

/** Side of the square panel for each ConfigMinimapSize. */
constexpr std::array<int, 3> kPanelSides{96, 128, 176};

/** Half a map cell: retail draws tiles and symbols from the top left of the cell at the map's position. */
constexpr int kHalfCell = 8;

/** Space between a whole floor and the panel's edge. */
constexpr float kFitPadding = 8.0f;

/** Largest scale of a whole floor, so that a map of a few rooms does not fill the panel with one tile. */
constexpr float kFitMaxScale = 2.0f;

/** Opaque, in the GS's alpha. */
constexpr int kOpaque = 0x80;

struct Rgb {
    int r;
    int g;
    int b;
};

constexpr Rgb kOutline{0x10, 0x10, 0x14};

bool hidden = false;
bool key_held = false;

void Fill(CPreSprite &sprite, int x, int y, int w, int h, Rgb color, int alpha = kOpaque) {
    sprite.Color(color.r, color.g, color.b, alpha);
    sprite.Vertex(x, y, 0);
    sprite.Vertex(x + w, y + h, 0);
}

/** Draws a one-pixel ring `out` pixels outside the panel, lit from the top left. */
void Ring(CPreSprite &sprite, const CMiniMapSymbol &map, int out, Rgb lit, Rgb shaded, int alpha = kOpaque) {
    const int x = map.ClipLeft() - out;
    const int y = map.ClipTop() - out;
    const int w = map.w + 2 * out;
    const int h = map.h + 2 * out;
    Fill(sprite, x, y, w, 1, lit, alpha);
    Fill(sprite, x, y + 1, 1, h - 2, lit, alpha);
    Fill(sprite, x, y + h - 1, w, 1, shaded, alpha);
    Fill(sprite, x + w - 1, y + 1, 1, h - 2, shaded, alpha);
}

void DrawFrame(CPreSprite &sprite, const CMiniMapSymbol &map, ConfigMinimapFrame frame) {
    if (frame == ConfigMinimapFrame::Thin) {
        Ring(sprite, map, 1, {0xB0, 0x98, 0x68}, {0xB0, 0x98, 0x68}, 0x70);
        return;
    }
    if (frame != ConfigMinimapFrame::Gold) {
        return;
    }
    Ring(sprite, map, 1, {0x30, 0x1C, 0x0C}, {0x58, 0x38, 0x18});
    Ring(sprite, map, 2, {0xC8, 0x90, 0x40}, {0x90, 0x5C, 0x24});
    Ring(sprite, map, 3, {0xF0, 0xC8, 0x78}, {0xB0, 0x74, 0x30});
    Ring(sprite, map, 4, {0x28, 0x18, 0x0C}, {0x18, 0x0E, 0x08});
    // A stud on each corner.
    const int left = map.ClipLeft() - 6;
    const int top = map.ClipTop() - 6;
    for (const int x : {left, left + map.w + 5}) {
        for (const int y : {top, top + map.h + 5}) {
            Fill(sprite, x, y, 7, 7, {0x28, 0x18, 0x0C});
            Fill(sprite, x + 1, y + 1, 5, 5, {0xB0, 0x74, 0x30});
            Fill(sprite, x + 1, y + 1, 4, 4, {0xE0, 0xB0, 0x60});
            Fill(sprite, x + 2, y + 2, 2, 2, {0xFF, 0xE8, 0xB0});
        }
    }
}

void Triangle(CPreSprite &prim, MinimapPoint a, MinimapPoint b, MinimapPoint c) {
    prim.Vertex(a.x, a.y, 0.0f);
    prim.Vertex(b.x, b.y, 0.0f);
    prim.Vertex(c.x, c.y, 0.0f);
}

/** Fills a convex shape given around `at`, in units of `size`. */
void Shape(CPreSprite &prim, MinimapPoint at, float size, std::initializer_list<MinimapPoint> points, Rgb color) {
    prim.Color(color.r, color.g, color.b, kOpaque);
    const auto  place = [&](MinimapPoint p) { return MinimapPoint{.x = at.x + p.x * size, .y = at.y + p.y * size}; };
    const auto *first = points.begin();
    for (const auto *p = first + 1; p + 1 < points.end(); ++p) {
        Triangle(prim, place(*first), place(*p), place(p[1]));
    }
}

void Diamond(CPreSprite &prim, MinimapPoint at, float w, float h, Rgb color) {
    Shape(prim, at, 1.0f, {
                              {0,  -h},
                              {w,  0 },
                              {0,  h },
                              {-w, 0 }
    },
          color);
}

void Box(CPreSprite &prim, MinimapPoint at, float left, float top, float right, float bottom, Rgb color) {
    Shape(prim, at, 1.0f, {
                              {left,  top   },
                              {right, top   },
                              {right, bottom},
                              {left,  bottom}
    },
          color);
}

void Disc(CPreSprite &prim, MinimapPoint at, float radius, Rgb color) {
    constexpr float k = std::numbers::sqrt2_v<float> / 2;
    Shape(prim, at, radius, {
                                {0,  -1},
                                {k,  -k},
                                {1,  0 },
                                {k,  k },
                                {0,  1 },
                                {-k, k },
                                {-1, 0 },
                                {-k, -k}
    },
          color);
}

/** Opens an untextured run of triangles clipped to the panel. */
void BeginShapes(CPreSprite &prim, const CMiniMapSymbol &map) {
    prim.Initialize(nullptr, nullptr);
    prim.Preset2D();
    prim.TextureMapEnable(0);
    prim.Begin(MG_PRIM_TRIANGLE);
    prim.SetScirror(map.ClipLeft(), map.ClipTop(), map.w, map.h);
}

void EndClipped(CPreSprite &prim) {
    prim.SetScirror(0, 0, mgScreenWidth - 1, mgScreenHeight - 1);
    prim.End();
}

bool OnMap(const CMiniMapSymbol &map, CMapParts &part, float *position, const CAutoMapParts *&cell) {
    cell = nullptr;
    if (part.name[0] == 0 || part.minimap_tile == -1) {
        return false;
    }
    part.GetPosition(position);
    if (map.GridCells().empty()) {
        return true;
    }
    cell = map.CellAt(position);
    return cell != nullptr && (cell->attr & AUTOMAP_ATTR_HIDE) == 0;
}

/** How much game.minimap_zoom shrinks the panel of a whole floor, which fills it and so cannot grow. */
float PanelShrink(const Config &config) {
    return config.minimap_mode == ConfigMinimapMode::FullFloor ? static_cast<float>(std::min(config.minimap_zoom, 100)) / 100.0f : 1.0f;
}

/** Works out the view for this frame from the settings and the player's place. */
MinimapView ViewFor(const CMiniMapSymbol &map, const float *position, const Config &config) {
    MinimapView view;
    view.middle = {.x = static_cast<float>(map.ClipLeft()) + static_cast<float>(map.w) / 2,
                   .y = static_cast<float>(map.ClipTop()) + static_cast<float>(map.h) / 2};
    view.world_x = position[0];
    view.world_z = position[2];
    view.cell_w = map.cell_w;
    view.cell_d = map.cell_d;
    view.scale = static_cast<float>(config.minimap_zoom) / 100.0f;

    view.new_icons = config.minimap_icons == ConfigMinimapIcons::New;

    if (config.minimap_mode == ConfigMinimapMode::FullFloor) {
        constexpr float      kFar = std::numeric_limits<float>::max();
        float                min_x = kFar;
        float                min_z = kFar;
        float                max_x = -kFar;
        float                max_z = -kFar;
        float                at[4];
        const CAutoMapParts *cell = nullptr;
        for (CMapParts &part : map.PlacedParts()) {
            if (OnMap(map, part, at, cell)) {
                min_x = std::min(min_x, at[0]);
                min_z = std::min(min_z, at[2]);
                max_x = std::max(max_x, at[0]);
                max_z = std::max(max_z, at[2]);
            }
        }
        if (min_x <= max_x) {
            // Fitted to the panel's full size first, so that the padding shrinks with the rest.
            const float shrink = PanelShrink(config);
            view.Fit(min_x, min_z, max_x, max_z, static_cast<float>(map.w) / shrink);
            view.scale *= shrink;
        }
    }
    return view;
}

void DrawTiles(const CMiniMapSymbol &map, bool rooms_revealed) {
    const MinimapView &view = map.view;
    CPreSprite         prim;
    prim.Initialize(nullptr, nullptr);
    prim.Preset2D();
    prim.Begin(MG_PRIM_TRIANGLE);
    prim.Texture(map.texture);
    prim.SetScirror(map.ClipLeft(), map.ClipTop(), map.w, map.h);
    const float          half = kMinimapTile / 2 * view.scale;
    const float          reach = static_cast<float>(map.w) / 2 + 2 * half;
    float                at[4];
    const CAutoMapParts *cell = nullptr;

    for (CMapParts &part : map.PlacedParts()) {
        if (!OnMap(map, part, at, cell)) {
            continue;
        }
        const bool explored = cell == nullptr || cell->visible;
        if (!explored && !rooms_revealed) {
            continue;
        }
        const MinimapPoint middle = view.Project(at[0], at[2]);
        if (!(std::abs(middle.x - view.middle.x) < reach && std::abs(middle.y - view.middle.y) < reach)) {
            continue;
        }
        const int shade = explored ? 0x80 : 0x30;
        prim.Color(shade, shade, shade, kOpaque);
        const int  u = part.minimap_tile % 16 * 16;
        const int  v = part.minimap_tile / 16 * 16;
        const auto corner = [&](int right, int down) {
            prim.TextureCrd(u + 16 * right, v + 16 * down);
            prim.Vertex(middle.x + (right != 0 ? half : -half), middle.y + (down != 0 ? half : -half), 0.0f);
        };
        corner(0, 0);
        corner(1, 0);
        corner(0, 1);
        corner(1, 0);
        corner(1, 1);
        corner(0, 1);
    }
    EndClipped(prim);
}

} // namespace

MinimapPoint MinimapView::Project(float x, float z) const {
    const float tile = kMinimapTile * scale;
    return {.x = middle.x + (x - world_x) / cell_w * tile, .y = middle.y + (z - world_z) / cell_d * tile};
}

void MinimapView::Fit(float min_x, float min_z, float max_x, float max_z, float side) {
    world_x = (min_x + max_x) / 2;
    world_z = (min_z + max_z) / 2;
    const float columns = (max_x - min_x) / cell_w + 1;
    const float rows = (max_z - min_z) / cell_d + 1;
    scale = std::min((side - 2 * kFitPadding) / (std::max(columns, rows) * kMinimapTile), kFitMaxScale);
}

bool PlaceCornerMinimap(CMiniMapSymbol &map, const Config &config) {
    if (config.minimap_position == ConfigMinimapPosition::Original) {
        map.corner = 0;
        return false;
    }
    const bool left = config.minimap_position == ConfigMinimapPosition::BottomLeft;
    // Even, so that the player stays in the exact middle.
    const int side = static_cast<int>(static_cast<float>(kPanelSides[static_cast<std::size_t>(config.minimap_size)]) * PanelShrink(config) / 2) * 2;
    const int panel_x = left ? kMinimapMargin : mgScreenWidth - kMinimapMargin - side;
    const int panel_y = mgScreenHeight - kMinimapMargin - side;
    map.corner = left ? -1 : 1;
    map.large = 0;
    map.x = static_cast<s16>(panel_x + side / 2 - kHalfCell);
    map.y = static_cast<s16>(panel_y + side / 2 - kHalfCell);
    map.w = static_cast<s16>(side);
    map.h = static_cast<s16>(side);
    return true;
}

bool CornerMinimapHidden() { return hidden; }

void StepCornerMinimap() {
    Config config = ConfigGet();
    if (hidden) {
        hidden = false;
        config.minimap_mode = ConfigMinimapMode::Follow;
    } else if (config.minimap_mode == ConfigMinimapMode::FullFloor) {
        hidden = true;
        return;
    } else {
        config.minimap_mode = ConfigMinimapMode::FullFloor;
    }
    ConfigChange(config);
}

void PortMinimapKey() {
    const Config &config = ConfigGet();
    const bool    held = !config.minimap_key.empty() && InputBindSourceHeld(config.minimap_key);
    const bool    pressed = held && !key_held;
    key_held = held;
    if (pressed && PortLoopNo == LOOP_DUNGEON && DngStatus.mode == DNG_STATUS_FIELD &&
        config.minimap_position != ConfigMinimapPosition::Original) {
        StepCornerMinimap();
    }
}

float MinimapSymbolScale(const MinimapView &view) { return view.scale < 0.75f ? 0.5f + view.scale / 3.0f : std::min(view.scale, 1.35f); }

void DrawCornerMinimap(CMiniMapSymbol &map, const float *position) {
    const Config &config = ConfigGet();
    map.view = ViewFor(map, position, config);

    CPreSprite panel;
    panel.Initialize(nullptr, nullptr);
    panel.Preset2D();
    panel.TextureMapEnable(0);
    panel.Begin(MG_PRIM_SPRITE);
    Fill(panel, map.ClipLeft(), map.ClipTop(), map.w, map.h, {0x08, 0x0A, 0x10}, config.minimap_background * kOpaque / 100);
    DrawFrame(panel, map, config.minimap_frame);
    panel.End();

    DrawTiles(map, (BattleAreaScene->minimap_reveal & MINIMAP_REVEAL_ROOMS) != 0);
}

void DrawMinimapIcon(CPreSprite &prim, const MinimapView &view, int symbol, const float *position) {
    const MinimapPoint at = view.Project(position[0], position[2]);
    const float        s = MinimapSymbolScale(view);

    switch (symbol) {
        case MINIMAP_SYMBOL_MONSTER:
        case MINIMAP_SYMBOL_MONSTER_BLINK:
            // A red diamond; the gate key's carrier has a gold middle.
            Diamond(prim, at, 4.5f * s, 4.5f * s, kOutline);
            Diamond(prim, at, 3.25f * s, 3.25f * s, {0xF0, 0x28, 0x28});
            if (symbol == MINIMAP_SYMBOL_MONSTER_BLINK) {
                Diamond(prim, at, 1.75f * s, 1.75f * s, {0xFF, 0xE0, 0x50});
            }
            break;
        case MINIMAP_SYMBOL_TREASURE_BOX:
            // A chest: lid, body and lock.
            Box(prim, at, -4.5f * s, -3.75f * s, 4.5f * s, 3.75f * s, kOutline);
            Box(prim, at, -3.5f * s, -2.75f * s, 3.5f * s, -0.75f * s, {0xE8, 0xA8, 0x40});
            Box(prim, at, -3.5f * s, 0.0f, 3.5f * s, 2.75f * s, {0xB0, 0x70, 0x28});
            Box(prim, at, -0.75f * s, -1.25f * s, 0.75f * s, 1.0f * s, {0xFF, 0xF0, 0xB0});
            break;
        case MINIMAP_SYMBOL_RANDOM_CIRCLE:
            // A ring.
            Disc(prim, at, 4.75f * s, kOutline);
            Disc(prim, at, 3.75f * s, {0xFF, 0xE8, 0x30});
            Disc(prim, at, 2.0f * s, kOutline);
            break;
        case MINIMAP_SYMBOL_GEOSTONE:
            // A tall crystal, lit on one side.
            Diamond(prim, at, 4.0f * s, 5.75f * s, kOutline);
            Diamond(prim, at, 2.75f * s, 4.25f * s, {0xE8, 0x30, 0xB8});
            Shape(prim, at, s, {
                                   {0,      -4.25f},
                                   {0,      4.25f },
                                   {-2.75f, 0     }
            },
                  {0xFF, 0x90, 0xE0});
            break;
        case MINIMAP_SYMBOL_SPHIDA_4:
        case MINIMAP_SYMBOL_SPHIDA_5: {
            // The hole's flag, in the colour the ball needs.
            const Rgb color = symbol == MINIMAP_SYMBOL_SPHIDA_4 ? Rgb{0xF0, 0x28, 0x28} : Rgb{0x30, 0x70, 0xFF};
            Box(prim, at, -1.0f * s, -7.0f * s, 1.0f * s, 1.0f * s, kOutline);
            Box(prim, at, -0.5f * s, -6.5f * s, 0.5f * s, 0.5f * s, {0xF0, 0xF0, 0xF0});
            Shape(prim, at, s, {
                                   {0.5f, -6.5f},
                                   {5.5f, -4.5f},
                                   {0.5f, -2.5f}
            },
                  color);
            break;
        }
        case MINIMAP_SYMBOL_SPHIDA_6:
        case MINIMAP_SYMBOL_SPHIDA_7:
            // The ball.
            Disc(prim, at, 3.75f * s, {0xF0, 0xF0, 0xF0});
            Disc(prim, at, 2.75f * s, symbol == MINIMAP_SYMBOL_SPHIDA_6 ? Rgb{0xF0, 0x28, 0x28} : Rgb{0x30, 0x70, 0xFF});
            break;
        default:
            break;
    }
}

void DrawMinimapArrow(const CMiniMapSymbol &map, CCharacter2 &chara) {
    float position[4];
    float rotation[4];
    chara.GetPosition(position);
    chara.GetRotation(rotation);
    const MinimapPoint at = map.view.Project(position[0], position[2]);
    const float        s = std::max(MinimapSymbolScale(map.view), 0.7f);
    // A character faces +Z at a rotation of zero.
    const MinimapPoint ahead = {.x = std::sin(rotation[1]), .y = std::cos(rotation[1])};
    const auto         place = [&](float forward, float side) {
        return MinimapPoint{.x = at.x + (ahead.x * forward - ahead.y * side) * s, .y = at.y + (ahead.y * forward + ahead.x * side) * s};
    };
    CPreSprite prim;
    BeginShapes(prim, map);
    const auto arrow = [&](float tip, float back, float notch, float wide, Rgb color) {
        prim.Color(color.r, color.g, color.b, kOpaque);
        Triangle(prim, place(tip, 0), place(-back, wide), place(-notch, 0));
        Triangle(prim, place(tip, 0), place(-notch, 0), place(-back, -wide));
    };
    arrow(8.0f, 6.5f, 3.0f, 6.0f, kOutline);
    arrow(6.0f, 4.75f, 2.25f, 4.25f, {0x50, 0xF0, 0x70});
    EndClipped(prim);
}
