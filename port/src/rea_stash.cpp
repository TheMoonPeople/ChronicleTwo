#include "common.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "editloop.hpp"
#include "gamedata.hpp"
#include "gamepad.hpp"
#include "gfx/gfx.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "mainloop_port.hpp"
#include "mapselect.hpp"
#include "menumain.hpp"
#include "mglib_port.hpp"
#include "platform/overlay.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"
#include "rea_stash.hpp"
#include "save_json.hpp"
#include "scenesnd.hpp"
#include "userdata.hpp"

namespace {

CGameDataUsed g_stash[kReaStashSize];

// _GET_TRAIN_NPC_POS seat 11 (event_func.cpp); villagers only ever get seats 0..8 (_GET_NPC_TRAIN_ETC column 1).
constexpr float kSeatX = 40.0f;
constexpr float kSeatZ = -170.0f;
constexpr float kSeatRadius = 75.0f;
constexpr int   kVisibleRows = 14;

bool menu_open = false;
int  pane = 0; // 0 bag, 1 stash
int  cursor[2] = {};
int  scroll[2] = {};
int  pad_previous = 0;
int  swallowed = 0;
bool key_previous[SDL_SCANCODE_COUNT] = {};
bool near_logged = false;
char status[128] = {};

bool KeyPressed(const bool *keys, SDL_Scancode code) { return keys != nullptr && keys[code] && !key_previous[code]; }

bool Empty(const CGameDataUsed &slot) { return slot.item_no <= 0; }

void SetCount(CGameDataUsed &slot, int count) {
    if (slot.used_type == USED_ITEM_TYPE_ATTACH) {
        slot.data.attach.num = static_cast<s16>(count);
    } else {
        slot.data.item.num = static_cast<s16>(count);
    }
}

bool OnTrain() {
    if (PortLoopNo != LOOP_EDIT || MenuMainScene == nullptr) {
        return false;
    }
    const int map_no = MenuMainScene->GetNowMapNo();
    if (map_no == 0x78) {
        return true; // the train map _GET_TRAIN_NPC_POS special-cases
    }
    const char *path = GetAddMapPath(map_no);
    return path != nullptr && std::strcmp(path, "trn/train") == 0;
}

int BagSize() { return GetNowBagMax(ITEM_BOARD_MAIN); }
int BagAll() { return std::min(GetNowBagMax(ITEM_BOARD_ALL), 150); }

int StackCap(const CGameDataUsed &slot) {
    CGameDataUsed copy = slot;
    if (!copy.CheckTypeEnableStack()) {
        return 1;
    }
    CDataCommon *common = GetCommonItemData(slot.item_no);
    return common != nullptr ? ReaStackCap(common->stack_num) : 1;
}

std::string Name(CGameDataUsed &slot) {
    if (Empty(slot)) {
        return "-";
    }
    char       buffer[64];
    const char *name = slot.GetName(ITEM_NAME_TYPE_PLAIN);
    bool        printable = name != nullptr && *name != 0;
    for (const char *c = name; printable && *c; c++) {
        printable = static_cast<unsigned char>(*c) >= 0x20 && static_cast<unsigned char>(*c) < 0x7F;
    }
    if (printable) {
        std::snprintf(buffer, sizeof buffer, "%.22s", name);
    } else {
        std::snprintf(buffer, sizeof buffer, "Item #%d", slot.item_no);
    }
    std::string text = buffer;
    if (slot.GetNum() > 1 || StackCap(slot) > 1) {
        text += " x" + std::to_string(slot.GetNum());
    }
    return text;
}

void Transfer() {
    CUserDataManager *user = GetUserDataMan();
    if (user == nullptr) {
        return;
    }
    if (pane == 0) {
        const int index = cursor[0];
        if (index >= BagAll()) {
            return;
        }
        CGameDataUsed &src = *user->GetUsedDataPtr(index);
        if (Empty(src)) {
            return;
        }
        if (!ReaStashAllowedType(src.item_type)) {
            std::snprintf(status, sizeof status, "Key items stay in the bag");
            return;
        }
        const int count = src.GetNum();
        const int moved = ReaStashMove(src, g_stash, kReaStashSize, StackCap(src), 0x7FFF);
        std::snprintf(status, sizeof status, moved == 0 ? "Stash is full" : "Stored %d", moved);
        CT_LOG_INFO(Menu, "rea stash: deposit bag {} moved {}/{}", index, moved, count);
    } else {
        CGameDataUsed &src = g_stash[cursor[1]];
        if (Empty(src)) {
            return;
        }
        int limit = 0x7FFF;
        CGameDataUsed copy = src;
        if (copy.CheckTypeEnableStack()) {
            if (CDataCommon *common = GetCommonItemData(src.item_no)) {
                int owned = 0;
                for (int i = 0; i < BagAll(); i++) {
                    CGameDataUsed *slot = user->GetUsedDataPtr(i);
                    if (slot->item_no == src.item_no) {
                        owned += slot->GetNum();
                    }
                }
                limit = std::max(0, std::max<int>(common->max_num, StackCap(src)) - owned);
            }
        }
        const int moved = ReaStashMove(src, user->GetUsedDataPtr(0), BagSize(), StackCap(src), limit);
        std::snprintf(status, sizeof status, moved == 0 ? "No room in the bag" : "Took %d", moved);
        CT_LOG_INFO(Menu, "rea stash: withdraw stash {} moved {}", cursor[1], moved);
    }
}

void Close() {
    menu_open = false;
    CT_LOG_INFO(Menu, "rea stash: closed ({} places in use)", ReaStashCount());
}

void DrawLine(const std::string &text, const gfx::LogicalMapping &mapping, int pixel, float lx, float ly) {
    const int x = static_cast<int>(mapping.offset_x + lx * mapping.scale_x);
    const int y = static_cast<int>(mapping.offset_y + ly * mapping.scale_y);
    OverlayDrawText(text, mapping, pixel, x, y);
}

} // namespace

bool ReaStashAllowedType(int item_data_type) { return item_data_type != ITEM_DATA_KEY_ITEM; }

bool ReaStashNearSeat(float x, float z) {
    const float dx = x - kSeatX;
    const float dz = z - kSeatZ;
    return dx * dx + dz * dz <= kSeatRadius * kSeatRadius;
}

int ReaStashMove(CGameDataUsed &src, CGameDataUsed *dst, int dst_count, int cap, int limit) {
    if (Empty(src) || dst == nullptr || limit <= 0) {
        return 0;
    }
    if (cap <= 1) {
        for (int i = 0; i < dst_count; i++) {
            if (Empty(dst[i])) {
                const int count = src.GetNum();
                dst[i] = src;
                src.Init();
                return count;
            }
        }
        return 0;
    }
    const int total = src.GetNum();
    int       remaining = std::min(total, limit);
    for (int i = 0; i < dst_count && remaining > 0; i++) {
        CGameDataUsed &slot = dst[i];
        if (&slot == &src || Empty(slot) || slot.item_no != src.item_no || slot.used_type != src.used_type) {
            continue;
        }
        const int add = std::min(remaining, cap - slot.GetNum());
        if (add > 0) {
            SetCount(slot, slot.GetNum() + add);
            remaining -= add;
        }
    }
    for (int i = 0; i < dst_count && remaining > 0; i++) {
        if (Empty(dst[i])) {
            const int add = std::min(remaining, cap);
            dst[i] = src;
            SetCount(dst[i], add);
            remaining -= add;
        }
    }
    const int moved = std::min(total, limit) - remaining;
    if (moved >= total) {
        src.Init();
    } else if (moved > 0) {
        SetCount(src, total - moved);
    }
    return moved;
}

CGameDataUsed *ReaStashData() { return g_stash; }

void ReaStashClear() {
    for (CGameDataUsed &slot : g_stash) {
        slot.Init();
    }
}

int ReaStashCount() {
    return static_cast<int>(std::count_if(std::begin(g_stash), std::end(g_stash), [](const CGameDataUsed &s) { return !Empty(s); }));
}

bool ReaStashMenuOpen() { return menu_open; }

void ReaStashBeforeLoopInit(int loop_no) {
    if (loop_no == LOOP_TITLE) {
        menu_open = false;
        ReaStashClear();
        ReaRoguelikeImport(ReaRoguelikeState{});
    }
}

void ReaStashPad() {
    const bool *keys = SDL_GetKeyboardState(nullptr);
    const int   raw = GamePad__2.pad[0].button;
    const int   pressed = raw & ~pad_previous;
    pad_previous = raw;
    const bool at_seat = OnTrain() && ReaStashNearSeat(CharaOldPos[0], CharaOldPos[2]);
    if (at_seat != near_logged) {
        near_logged = at_seat;
        CT_LOG_INFO(Menu, "rea stash: {} the storage seat (map {}, x {:.0f} z {:.0f})", at_seat ? "at" : "left",
                    MenuMainScene != nullptr ? MenuMainScene->GetNowMapNo() : -1, CharaOldPos[0], CharaOldPos[2]);
    }
    if (!menu_open) {
        const bool chord = (raw & PAD_L1) && (raw & PAD_R1) && (pressed & PAD_TRIANGLE);
        if (at_seat && (KeyPressed(keys, SDL_SCANCODE_F8) || chord)) {
            menu_open = true;
            pane = 0;
            status[0] = 0;
            swallowed |= raw;
            CT_LOG_INFO(Menu, "rea stash: opened ({} places in use)", ReaStashCount());
        }
    } else {
        if (!OnTrain()) {
            Close();
        } else {
            const int rows = pane == 0 ? BagAll() : kReaStashSize;
            if ((pressed & PAD_UP) || KeyPressed(keys, SDL_SCANCODE_UP)) {
                cursor[pane] = (cursor[pane] + rows - 1) % rows;
            }
            if ((pressed & PAD_DOWN) || KeyPressed(keys, SDL_SCANCODE_DOWN)) {
                cursor[pane] = (cursor[pane] + 1) % rows;
            }
            if ((pressed & PAD_L1) || KeyPressed(keys, SDL_SCANCODE_PAGEUP)) {
                cursor[pane] = std::max(0, cursor[pane] - kVisibleRows);
            }
            if ((pressed & PAD_R1) || KeyPressed(keys, SDL_SCANCODE_PAGEDOWN)) {
                cursor[pane] = std::min(rows - 1, cursor[pane] + kVisibleRows);
            }
            if ((pressed & (PAD_LEFT | PAD_RIGHT)) || KeyPressed(keys, SDL_SCANCODE_LEFT) || KeyPressed(keys, SDL_SCANCODE_RIGHT)) {
                pane ^= 1;
            }
            cursor[0] = std::clamp(cursor[0], 0, std::max(0, BagAll() - 1));
            if ((pressed & PAD_CROSS) || KeyPressed(keys, SDL_SCANCODE_RETURN)) {
                Transfer();
            } else if ((pressed & (PAD_CIRCLE | PAD_TRIANGLE)) || KeyPressed(keys, SDL_SCANCODE_F8) || KeyPressed(keys, SDL_SCANCODE_ESCAPE)) {
                Close();
            }
        }
        swallowed |= raw;
    }
    if (keys != nullptr) {
        std::copy(keys, keys + SDL_SCANCODE_COUNT, key_previous);
    }
    swallowed &= raw;
    GamePad__2.pad[0].button &= ~swallowed;
}

void ReaStashDraw() {
    if (!menu_open && !near_logged) {
        return;
    }
    const gfx::LogicalMapping mapping = gfx::GetUiMapping(gfx::kMainTarget);
    const int pixel = std::max(1, OverlayPixelSize(gfx::GetLogicalMapping(gfx::kMainTarget)));
    if (!menu_open) {
        DrawLine("STORAGE SEAT: F8 OR L1+R1+TRIANGLE TO OPEN THE STASH", mapping, pixel, 40.0f, 420.0f);
        return;
    }
    CUserDataManager *user = GetUserDataMan();
    if (user == nullptr) {
        return;
    }
    DrawLine("TRAIN STASH  (" + std::to_string(ReaStashCount()) + "/" + std::to_string(kReaStashSize) + " used)", mapping, pixel, 40.0f, 60.0f);
    const int sizes[2] = {BagAll(), kReaStashSize};
    for (int p = 0; p < 2; p++) {
        scroll[p] = std::clamp(scroll[p], std::max(0, cursor[p] - kVisibleRows + 1), cursor[p]);
        const float x = p == 0 ? 40.0f : 340.0f;
        DrawLine(std::string(pane == p ? "> " : "  ") + (p == 0 ? "BAG" : "STASH"), mapping, pixel, x, 90.0f);
        for (int r = 0; r < kVisibleRows && scroll[p] + r < sizes[p]; r++) {
            const int      index = scroll[p] + r;
            CGameDataUsed &slot = p == 0 ? *user->GetUsedDataPtr(index) : g_stash[index];
            char           line[96];
            std::snprintf(line, sizeof line, "%s%3d %s", (pane == p && cursor[p] == index) ? "-" : " ", index + 1, Name(slot).c_str());
            DrawLine(line, mapping, pixel, x, 115.0f + 22.0f * static_cast<float>(r));
        }
    }
    DrawLine("LEFT/RIGHT PANE  UP/DOWN MOVE  L1/R1 PAGE  CROSS MOVE STACK  CIRCLE CLOSE", mapping, pixel, 40.0f, 115.0f + 22.0f * kVisibleRows + 10.0f);
    if (status[0] != 0) {
        DrawLine(status, mapping, pixel, 40.0f, 115.0f + 22.0f * kVisibleRows + 34.0f);
    }
}

void ReaPcExport(SaveDocument &document) {
    const ReaRoguelikeState state = ReaRoguelikeExport();
    document.rea_roguelike.emplace();
    document.rea_roguelike->levels.assign(std::begin(state.levels), std::end(state.levels));
    document.rea_roguelike->banked = state.banked;
    document.rea_stash.emplace();
    for (int i = 0; i < kReaStashSize; i++) {
        if (!Empty(g_stash[i])) {
            document.rea_stash->places.push_back({i, g_stash[i]});
        }
    }
}

void ReaPcImport(const SaveDocument &document) {
    ReaRoguelikeState state;
    if (document.rea_roguelike) {
        for (int i = 0; i < kReaChoiceCount && i < static_cast<int>(document.rea_roguelike->levels.size()); i++) {
            state.levels[i] = document.rea_roguelike->levels[i];
        }
        state.banked = document.rea_roguelike->banked;
    }
    ReaRoguelikeImport(state);
    ReaStashClear();
    int dropped = 0;
    if (document.rea_stash) {
        for (const auto &[slot, item] : document.rea_stash->places) {
            if (slot >= 0 && slot < kReaStashSize && Empty(g_stash[slot])) {
                g_stash[slot] = item;
            } else {
                // Out-of-range or doubled place: keep the item in the first free place instead.
                CGameDataUsed copy = item;
                if (ReaStashMove(copy, g_stash, kReaStashSize, 1, 1) == 0) {
                    dropped++;
                }
            }
        }
    }
    CT_LOG_INFO(Menu, "rea stash: {} places loaded{}", ReaStashCount(), dropped ? " (some did not fit)" : "");
}
