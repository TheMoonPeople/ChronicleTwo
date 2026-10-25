// nlohmann must precede the game headers, whose macros it would otherwise see.
// clang-format off
#include "rea_map_rotation.hpp"
#include "platform/native_config.hpp"
// clang-format on

#include "common.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "automap.hpp"
#include "rea_mod.hpp"
#include "dng_main.hpp"
#include "gfx/gfx.hpp"
#include "maintex.hpp"
#include "mg_memory.hpp"
#include "mglib.hpp"
#include "scenesnd.hpp"
#include "test_hooks.hpp"

namespace {

constexpr gfx::UiAnchor kMiniMapAnchor = gfx::UiAnchor::Side(1, -1, true);

/**
 * Blocks of the room preset table, which retail spells as 0x62 for its 0x18-byte entries.
 */
constexpr int kRoomTableBlocks = static_cast<int>((sizeof(AUTOMAP_ROOM_INFO) * AUTOMAP_ROOM_INFO_MAX + 15) / 16) + 2;

/**
 * Part index and attribute of one cell of a room preset.
 */
using RoomCell = std::pair<s16, s16>;

/**
 * One room preset of a dungeon_rooms document.
 */
struct RoomPreset {
    int                                 id;    /**< Number the script gives the layout. */
    int                                 w;     /**< Width of the layout in cells. */
    int                                 h;     /**< Height of the layout in cells. */
    int                                 rate;  /**< Chance out of 100 that random room selection keeps the layout. */
    int                                 fixed; /**< Above zero keeps the layout out of random room selection. */
    std::vector<std::vector<RoomCell> > table; /**< Cells of each row, in script order. */
};

/**
 * Typed contents of a dungeon_rooms document.
 */
struct RoomPresets {
    std::optional<std::pair<float, float> > cell_size; /**< Cell width and depth, when the script sets them. */
    std::vector<RoomPreset>                 rooms;     /**< Room presets, in script order. */
};

/**
 * Largest cell count of one room preset, far above any retail layout, so its table size stays in range.
 */
constexpr int kRoomCellMax = 0x10000;

/**
 * Parses a dungeon_rooms document.
 */
RoomPresets ParseRoomPresets(const native_config::Json &document) {
    using namespace native_config;
    RoomPresets presets;
    const auto  cell_w = OptionalFloat(document, "cell_w");
    const auto  cell_d = OptionalFloat(document, "cell_d");
    if (cell_w.has_value() != cell_d.has_value()) {
        throw std::runtime_error("cell_w and cell_d go together");
    }
    if (cell_w) {
        presets.cell_size.emplace(*cell_w, *cell_d);
    }
    for (const auto &room : Array(document, "rooms")) {
        RoomPreset preset{.id = Int(room, "id"), .w = Int(room, "w"), .h = Int(room, "h"), .rate = Int(room, "rate"), .fixed = Int(room, "fixed"), .table = {}};
        if (preset.w < 0 || preset.h < 0 || (preset.h != 0 && preset.w > kRoomCellMax / preset.h)) {
            throw std::runtime_error("room size out of range");
        }
        for (const auto &row : Array(room, "table")) {
            if (!row.is_array()) {
                throw std::runtime_error("room table row is not an array");
            }
            auto &cells = preset.table.emplace_back();
            for (const auto &cell : row) {
                if (!cell.is_array() || cell.size() != 2) {
                    throw std::runtime_error("room cell needs a part and an attribute");
                }
                cells.emplace_back(static_cast<s16>(Int(cell[0])), static_cast<s16>(Int(cell[1])));
            }
        }
        presets.rooms.push_back(std::move(preset));
    }
    return presets;
}

/**
 * Fills one preset entry and its cell table as ROOM_ID, ROOM_SIZE, ROOM_RATE, ROOM_FIXED and RD do.
 */
void ApplyRoomPreset(AUTOMAP_ROOM_INFO &info, const RoomPreset &preset, mgCMemory *mem) {
    info.id = preset.id;
    const u32 bytes = static_cast<u32>(preset.w) * static_cast<u32>(preset.h) * 4;
    info.w = preset.w;
    info.h = preset.h;
    const u32 blocks = (bytes & 0xF) != 0 ? (bytes >> 4) + 1 : bytes >> 4;
    info.table = static_cast<s16 *>(::operator new[](bytes, mem->Alloc(static_cast<int>(blocks) + 2)));
    info.rate = preset.rate;
    info.fixed = preset.fixed;

    // A row of the wrong width is ignored, as retail's RD ignores it; rows past the height are dropped.
    s16 *cursor = info.table;
    int  rows = 0;
    for (const auto &row : preset.table) {
        if (std::cmp_not_equal(row.size(), preset.w)) {
            continue;
        }
        if (rows++ == preset.h) {
            break;
        }
        for (const auto &[part, attribute] : row) {
            *cursor++ = part;
            *cursor++ = attribute;
        }
    }
}

} // namespace

// game.rea_minimap_small: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.22: the PS2 world-to-map factor
// 8.0 -> 5.34 (0x40AB) and tile 8 -> 6, 4 -> 3, in this port's 16-pixel cell units (x2): cell 16 -> 10.68,
// tile 16 -> 12, half offset 8 -> 6. Tiles, arrow and dots scale together.
// game.rea_map_rotation (0.0.0.26): the small map's 1/3 steps scale every cell, tile, half and the scissor.
static float g_rea_map_scale = 1.0f;
static void  ReaMapBegin(int large) { g_rea_map_scale = large ? 1.0f : ReaMapScale(); }
static int   ReaMapS(int v) { return g_rea_map_scale == 1.0f ? v : static_cast<int>(v * g_rea_map_scale + 0.5f); }
static float ReaMiniCell() { return (ReaMod(&Config::rea_minimap_small) ? 16.0f * 5.34375f / 8.0f : 16.0f) * g_rea_map_scale; }
static int ReaMiniTile() { return ReaMapS(ReaMod(&Config::rea_minimap_small) ? 12 : 16); }
static int ReaMiniHalf() { return ReaMapS(ReaMod(&Config::rea_minimap_small) ? 6 : 8); }

PORT_OVERRIDE void CMiniMapSymbol::SetMapInfo(CMap *new_map, CAutoMapParts *new_grid, int width, int height,
                                              float cell_width, float cell_depth) {
    if (!new_map) {
        return;
    }
    map = new_map;
    grid = new_grid;
    grid_w = width;
    grid_h = height;
    cell_w = cell_width;
    cell_d = cell_depth;
    int capacity = 0;
    parts_table = new_map->GetPlacPartsTable(&capacity);
    parts_num = 0;
    while (parts_table && parts_num < capacity && parts_table[parts_num].name[0]) {
        ++parts_num;
    }
    texture = mgTexManager.GetTexture("minimap1", -1);
    info = nullptr;
    char floor_name[sizeof(BattleAreaScene->map_name)];
    std::memcpy(floor_name, BattleAreaScene->map_name, sizeof floor_name);
    floor_name[sizeof floor_name - 1] = 0;
    if (std::strlen(floor_name) == 7) {
        floor_name[6] = 0;
    }
    for (auto &entry : MiniMapInfoData) {
        if (std::strcmp(entry.name, floor_name) == 0) {
            info = &entry;
            break;
        }
    }
    if (!info) {
        return;
    }
    for (int i = 0; i < parts_num; ++i) {
        auto &part = parts_table[i];
        part.minimap_tile = -1;
        // The final entry has an empty string, not a null pointer.
        for (std::size_t j = 0; j < std::size(PartsInfoData) && j < std::size(info->tile); ++j) {
            const char *name = PartsInfoData[j].name;
            if (!name || !*name) {
                break;
            }
            if (std::strcmp(name, part.parts_name) == 0) {
                part.minimap_tile = info->tile[j];
            }
        }
    }
}

PORT_OVERRIDE void CMiniMapSymbol::DrawSymbolOpen() {
    prim.Initialize(nullptr, nullptr);
    prim.Preset2D();
    prim.Begin(MG_PRIM_SPRITE);
    ReaMapBegin(large);
    prim.Color(0x80, 0x80, 0x80, ReaMapAlpha(0x60, large));
    prim.Texture(TEX_SystenFrame);
    prim.SetScirror(x - ReaMapS(w) / 2, y - ReaMapS(h) / 2, ReaMapS(w), ReaMapS(h));
    // Symbols other objects draw between Open and Close are part of the map, so they stay anchored with it.
    gfx::SetUiAnchor(kMiniMapAnchor);
}

PORT_OVERRIDE void CMiniMapSymbol::DrawSymbolClose() {
    prim.SetScirror(0, 0, mgScreenWidth - 1, mgScreenHeight - 1);
    prim.End();
    blink_cnt++;

    if (blink_cnt > 30) {
        blink_cnt = 0;
    }

    gfx::SetUiAnchor({});
}

// REA mod (PC port): colour the next DrawSymbol uses instead of its table colour (blue respawn markers), or -1.
int g_rea_symbol_rgb = -1;

PORT_OVERRIDE void CMiniMapSymbol::DrawSymbol(float *pos, int symbol) {
    // Retail table (ps2/src/automap.cpp symbol_table): symbol, r, g, b, w, h, blink, need_visible.
    static const MINIMAP_SYMBOL_INFO kTable[] = {
        {MINIMAP_SYMBOL_MONSTER_BLINK, 255, 0,   0,   10, 10, 1, 1},
        {MINIMAP_SYMBOL_MONSTER,       255, 0,   0,   10, 10, 0, 1},
        {MINIMAP_SYMBOL_TREASURE_BOX,  96,  64,  0,   10, 10, 0, 1},
        {MINIMAP_SYMBOL_RANDOM_CIRCLE, 255, 255, 0,   10, 10, 0, 1},
        {MINIMAP_SYMBOL_GEOSTONE,      255, 0,   180, 10, 10, 0, 1},
        {MINIMAP_SYMBOL_SPHIDA_6,      255, 0,   0,   10, 10, 1, 0},
        {MINIMAP_SYMBOL_SPHIDA_7,      0,   0,   255, 10, 10, 1, 0},
        {MINIMAP_SYMBOL_SPHIDA_4,      255, 0,   0,   14, 14, 0, 0},
        {MINIMAP_SYMBOL_SPHIDA_5,      0,   64,  255, 14, 14, 0, 0},
        {MINIMAP_SYMBOL_END,           0,   0,   0,   0,  0,  0, 0}
    };
    float delta[4];

    if (BattleAreaScene->boss_map != 0 || (!large && ReaMapHidden())) {
        return;
    }
    ReaMapBegin(large);

    sceVu0SubVector(delta, pos, center);
    float size_x = cell_w;
    float ratio = delta[0] / size_x;
    int   screen_x = x + static_cast<int>(ReaMiniCell() * ratio);
    int   screen_y = y + static_cast<int>(ReaMiniCell() * (delta[2] / cell_d));
    int   cell_x = static_cast<int>((pos[0] + 0.5f * size_x) / size_x);
    int   cell_z = static_cast<int>((pos[2] + 0.5f * cell_d) / cell_d);
    int   revealed = false;

    if (grid != nullptr && (grid + cell_z * grid_w)[cell_x].visible) {
        revealed = true;
    }

    if (BattleAreaScene->minimap_reveal & MINIMAP_REVEAL_SYMBOLS) {
        revealed = true;
    }

    for (const MINIMAP_SYMBOL_INFO *symbol_info = kTable; symbol_info->symbol != MINIMAP_SYMBOL_END; symbol_info++) {
        if (symbol_info->symbol == symbol) {
            if ((!symbol_info->need_visible || revealed) && (!symbol_info->blink || blink_cnt < 16)) {
                if (g_rea_symbol_rgb >= 0) {
                    prim.Color((g_rea_symbol_rgb >> 16) & 0xFF, (g_rea_symbol_rgb >> 8) & 0xFF, g_rea_symbol_rgb & 0xFF, ReaMapAlpha(0x80, large));
                } else {
                    prim.Color(symbol_info->r, symbol_info->g, symbol_info->b, ReaMapAlpha(0x80, large));
                }
                prim.SetIStretch(screen_x - symbol_info->w / 2 + ReaMiniHalf(), screen_y - symbol_info->h / 2 + ReaMiniHalf(), symbol_info->w, symbol_info->w, 0xBA, 0xF6, 10, 10);
            }

            break;
        }
    }
}

PORT_OVERRIDE void CMiniMapSymbol::DrawSymbol_Chara(CCharacter2 *chara) {
    gfx::UiAnchorScope anchor(kMiniMapAnchor);

    float pos[4];
    float rot[4];

    if (chara == nullptr) {
        return;
    }

    if (BattleAreaScene->boss_map != 0 || (!large && ReaMapHidden())) {
        return;
    }
    ReaMapBegin(large);

    chara->GetPosition(pos);
    chara->GetRotation(rot);
    sceVu0SubVector(pos, pos, center);
    int        screen_x = x + static_cast<int>(ReaMiniCell() * (pos[0] / cell_w)) + ReaMiniHalf();
    int        screen_y = y + static_cast<int>(ReaMiniCell() * (pos[2] / cell_d)) + ReaMiniHalf();
    float      angle = rot[1];
    CPreSprite sprite;
    sprite.Initialize(nullptr, nullptr);
    sprite.Preset2D();
    sprite.Begin(MG_PRIM_TRIANGLE_STRIP);
    sprite.Color(0x80, 0x80, 0x80, ReaMapAlpha(0x60, large));
    sprite.Texture(TEX_SystenFrame);
    sprite.SetScirror(x - ReaMapS(w) / 2, y - ReaMapS(h) / 2, ReaMapS(w), ReaMapS(h));
    int off_x = static_cast<int>(-7.0f * sinf(angle) - -6.0f * cosf(angle));
    int off_y = static_cast<int>(-6.0f * sinf(angle) + -7.0f * cosf(angle));
    sprite.TextureCrd(0xC4, 0xF2);
    sprite.Vertex(screen_x + off_x, screen_y + off_y, 0);
    off_x = static_cast<int>(-7.0f * sinf(angle) - 6.0f * cosf(angle));
    off_y = static_cast<int>(6.0f * sinf(angle) + -7.0f * cosf(angle));
    sprite.TextureCrd(0xD0, 0xF2);
    sprite.Vertex(screen_x + off_x, screen_y + off_y, 0);
    off_x = static_cast<int>(7.0f * sinf(angle) - -6.0f * cosf(angle));
    off_y = static_cast<int>(-6.0f * sinf(angle) + 7.0f * cosf(angle));
    sprite.TextureCrd(0xC4, 0x100);
    sprite.Vertex(screen_x + off_x, screen_y + off_y, 0);
    off_x = static_cast<int>(7.0f * sinf(angle) - 6.0f * cosf(angle));
    off_y = static_cast<int>(6.0f * sinf(angle) + 7.0f * cosf(angle));
    sprite.TextureCrd(0xD0, 0x100);
    sprite.Vertex(screen_x + off_x, screen_y + off_y, 0);
    sprite.SetScirror(0, 0, mgScreenWidth - 1, mgScreenHeight - 1);
    sprite.End();
}

PORT_OVERRIDE void CMiniMapSymbol::Draw(float *pos) {
    gfx::UiAnchorScope anchor(kMiniMapAnchor);

    if (map == nullptr) {
        return;
    }

    CMapParts *parts = parts_table;

    if (parts == nullptr) {
        return;
    }

    if (BattleAreaScene->boss_map != 0) {
        return;
    }

    if (!large && ReaMapHidden()) {
        return;
    }
    ReaMapBegin(large);
    sceVu0CopyVector(center, pos);
    const bool dimmed = (BattleAreaScene->minimap_reveal & MINIMAP_REVEAL_ROOMS) != 0;

    CPreSprite sprite;
    CPreSprite spare;
    float      part_pos[4];
    float      delta[4];
    sprite.Initialize(nullptr, nullptr);
    sprite.Preset2D();
    sprite.Begin(MG_PRIM_SPRITE);
    sprite.Texture(texture);
    // game.rea_minimap_opacity: REA's fainter minimap (backdrop 0x18, tiles 0x20; the unexplored tile stays 0).
    const bool rea_faint = ReaMod(&Config::rea_minimap_opacity);
    sprite.Color(0x80, 0x80, 0x80, ReaMapAlpha(rea_faint ? 0x18 : 0x60, large));
    sprite.SetScirror(x - ReaMapS(w) / 2, y - ReaMapS(h) / 2, ReaMapS(w), ReaMapS(h));

    for (int i = 0; i < parts_num; i++) {
        if (parts->name[0] != 0) {
            int tile = parts->minimap_tile;

            if (tile == -1) {
                parts++;
                continue;
            }

            int tile_u = (tile % 16) * 16;
            int tile_v = (tile / 16) * 16;
            parts->GetPosition(part_pos);
            sceVu0SubVector(delta, part_pos, center);
            float          rate_z = delta[2] / cell_d;
            float          rate_x = delta[0] / cell_w;
            float          screen_x = static_cast<float>(x) + ReaMiniCell() * rate_x;
            float          screen_y = y + rate_z * ReaMiniCell();
            float          size_d = cell_d;
            CAutoMapParts *cells = grid;

            if (cells != nullptr) {
                s16            width = grid_w;
                CAutoMapParts *cell = &cells[width * static_cast<int>(part_pos[2] / size_d) + static_cast<int>(part_pos[0] / size_d)];

                if (cell->attr & AUTOMAP_ATTR_HIDE) {
                    parts++;
                    continue;
                }

                if (cell->visible) {
                    sprite.Color(0x80, 0x80, 0x80, ReaMapAlpha(rea_faint ? 0x20 : 0x80, large));
                } else if (dimmed) {
                    sprite.Color(0x30, 0x30, 0x30, ReaMapAlpha(rea_faint ? 0x20 : 0x80, large));
                } else {
                    sprite.Color(0x30, 0x30, 0x30, 0);
                }
            }

            int rect_x = static_cast<int>(screen_x);
            if (ReaMiniTile() != 16 || g_rea_map_scale != 1.0f) {
                sprite.SetIStretch(rect_x, static_cast<int>(screen_y), ReaMiniTile(), ReaMiniTile(), tile_u, tile_v, 16, 16);
            } else {
                sprite.SetIStretch(rect_x, static_cast<int>(screen_y), ReaMiniTile(), ReaMiniTile(), tile_u, tile_v, 16, 16);
            }
        }

        parts++;
    }

    sprite.SetScirror(0, 0, mgScreenWidth - 1, mgScreenHeight - 1);
    sprite.End();
}

PORT_OVERRIDE void CAutoMapGen::SetupRoomInfo(char *name, int /*length*/, mgCMemory *mem) {
    // Build follows, so a fixed seed fixes the layout and the treasure and monster placement after it.
    if (const auto seed = GameSeed()) {
        srand(*seed);
    }
    room_info = new (mem->Alloc(kRoomTableBlocks)) AUTOMAP_ROOM_INFO[AUTOMAP_ROOM_INFO_MAX];

    for (int i = 0; i < AUTOMAP_ROOM_INFO_MAX; i++) {
        AUTOMAP_ROOM_INFO *preset = &room_info[i];
        preset->id = -1;
        preset->fixed = 0;
        preset->table = nullptr;
    }

    room_info_num = 0;
    const auto presets = native_config::ReadBuffer<RoomPresets>(name, "dungeon_rooms", ParseRoomPresets);
    if (!presets) {
        return;
    }
    if (presets->cell_size) {
        cell_w = presets->cell_size->first;
        cell_d = presets->cell_size->second;
    }
    // Retail writes past the table for more than AUTOMAP_ROOM_INFO_MAX rooms; the port keeps the first ones.
    for (const auto &preset : presets->rooms) {
        if (room_info_num == AUTOMAP_ROOM_INFO_MAX) {
            break;
        }
        ApplyRoomPreset(room_info[room_info_num++], preset, mem);
    }
}
