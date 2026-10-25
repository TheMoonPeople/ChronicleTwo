#include "common.h"

#include "rea_backfloor.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "dng_main.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "mainloop_port.hpp"
#include "menucls1.hpp"
#include "menudraw.hpp"
#include "menumain.hpp"
#include "menusys.hpp"
#include "mglib.hpp"
#include "rea_mod.hpp"
#include "savedata.hpp"
#include "scenesnd.hpp"

namespace {

int            g_depth = 0;
int            g_origin_floor = -1;
int            g_stage = -1;
bool           g_pending = false;
bool           g_restored = false;
bool           g_jester_done = false;
int            g_last_item = -1;
int            g_last_num = 0;
ReaFallTracker g_fall;

bool On() { return ReaMod(&Config::rea_backfloors); }

// Shared by the game and the tests: arm a fresh copy of floor on stage.
void Begin(int stage, int floor) {
    if (g_depth == 0) {
        g_origin_floor = floor;
        g_stage = stage;
    }
    g_pending = true;
}

void NewFloor() {
    g_jester_done = false;
    g_last_item = -1;
    g_last_num = 0;
}

} // namespace

bool ReaBackFloorFallStep(ReaFallTracker &t, float y) {
    if (!t.have) {
        t = {};
        t.have = true;
        t.ref = t.prev = y;
        return false;
    }
    const float dy = y - t.prev;
    t.prev = y;
    if (std::fabs(dy) < kReaBackFloorFallSpeed) {
        // Standing, walking or on a slope: this is footing.
        t.ref = y;
        t.frames = 0;
        return false;
    }
    if (dy > 0.0f) {
        // Rising (jump, lift): not a fall; keep the reference.
        t.frames = 0;
        return false;
    }
    ++t.frames;
    if (t.frames >= kReaBackFloorFallFrames && t.ref - y >= kReaBackFloorFallDistance) {
        t.have = false;
        return true;
    }
    return false;
}

int ReaBackFloorStatPercent(int depth) { return 100 + 10 * std::clamp(depth, 0, kReaBackFloorDepthMax); }

int ReaBackFloorLootFloor(int floor, int depth, int last_floor) {
    if (depth <= 0 || floor >= last_floor) {
        return floor;
    }
    return std::min(floor + depth, last_floor);
}

std::string ReaBackFloorHudText(int depth) {
    if (depth <= 0) {
        return {};
    }
    return std::format("Back Floor {}", std::min(depth, kReaBackFloorDepthMax));
}

bool ReaBackFloorWantsJester(int depth, bool already_placed, int flags, int item0) {
    return depth > 0 && depth % kReaBackFloorJesterEvery == 0 && !already_placed && (flags & 1) == 0 &&
           (flags & kReaChestMimic) == 0 && (flags & kReaChestTwoItems) == 0 && item0 > 0;
}

int ReaBackFloorJesterFlags(int flags) { return (flags & ~kReaChestKindMask) | kReaChestTwoItems; }

void ReaBackFloorAdjustChest(int &flags, int item0, int num0, int &item1, int &num1) {
    const int depth = ReaBackFloorDepth();
    if (depth <= 0) {
        return;
    }
    if (ReaBackFloorWantsJester(depth, g_jester_done, flags, item0)) {
        // The second item is the previous ordinary chest's roll on this floor, or a second of the first.
        item1 = g_last_item > 0 ? g_last_item : item0;
        num1 = g_last_item > 0 ? std::max(1, g_last_num) : std::max(1, num0);
        flags = ReaBackFloorJesterFlags(flags);
        g_jester_done = true;
        CT_LOG_INFO(Dungeon, "rea: jester chest on back floor {} (items {} x{}, {} x{})", depth, item0, num0, item1, num1);
        return;
    }
    if ((flags & 1) == 0 && (flags & kReaChestMimic) == 0 && item0 > 0) {
        g_last_item = item0;
        g_last_num = num0;
    }
}

int ReaBackFloorDepth() { return On() ? g_depth : 0; }
int ReaBackFloorOrigin() { return g_origin_floor; }
int ReaBackFloorStage() { return g_stage; }

void ReaBackFloorReset() {
    g_depth = 0;
    g_origin_floor = -1;
    g_stage = -1;
    g_pending = false;
    g_restored = false;
    g_fall = {};
    NewFloor();
}

void ReaBackFloorRestore(int depth, int origin, int stage) {
    ReaBackFloorReset();
    if (depth <= 0 || origin < 0 || stage < 0) {
        return;
    }
    g_depth = std::min(depth, kReaBackFloorDepthMax);
    g_origin_floor = origin;
    g_stage = stage;
    g_restored = true;
    CT_LOG_INFO(Dungeon, "rea: restored back floor {} (stage {}, origin floor {})", g_depth, g_stage, g_origin_floor);
}

void ReaBackFloorTestBegin(int stage, int floor) { Begin(stage, floor); }

void ReaBackFloorFloorLoaded() { g_fall = {}; }

void ReaBackFloorTick() {
    if (!On() || g_pending || MainChara__2 == nullptr || DngSaveDataDungeon == nullptr || !PortDungeonFieldControl()) {
        g_fall.have = false;
        return;
    }
    // 0.0.0.31: every dungeon; boss maps never chain.
    const int stage = DngSaveDataDungeon->stage_id;
    if (stage < 0 || BattleAreaScene == nullptr || BattleAreaScene->boss_map != 0 || DngStatus.mode == DNG_STATUS_EXIT) {
        g_fall.have = false;
        return;
    }
    float pos[4];
    MainChara__2->GetPosition(pos);
    if (!ReaBackFloorFallStep(g_fall, pos[1])) {
        return;
    }
    if (g_depth >= kReaBackFloorDepthMax) {
        return;
    }
    const int floor = DngSaveDataDungeon->floor_id[stage];
    Begin(stage, floor);
    // The same hand-off as the floor's own exit (dng_main) and _GOTO_DNG: the dungeon mode ends and
    // starts again on the same floor id, which generates the floor anew.
    INIT_LOOP_ARG arg;
    arg.map_no = stage;
    arg.floor_no = floor;
    arg.event_no = -1;
    NextLoop(LOOP_DUNGEON, arg);
    // A fall is not a rest: the exit path's party cure is skipped.
    BattleAreaScene->pause_flag |= DNG_PAUSE_EXIT_HEAL;
    DngStatus.mode = DNG_STATUS_EXIT;
    CT_LOG_INFO(Dungeon, "rea: back floor {} under floor {} of stage {} (origin {})", g_depth + 1, floor, stage, g_origin_floor);
}

void ReaBackFloorDrawHud() {
    const int depth = ReaBackFloorDepth();
    if (depth <= 0 || PortLoopNo != LOOP_DUNGEON || MenuPosData != nullptr || !PortDungeonFieldControl()) {
        return;
    }
    // Retail look: the menus' dark fill box under the menu font in the gold the floor lists use.
    const std::string text = ReaBackFloorHudText(depth);
    std::string       copy = text;
    CMenuFont         font;
    int               w = 0;
    int               h = 0;
    font.SetStr(copy.data());
    font.CalcDrawWH(font.str, &w, &h);
    const int pad_x = 12;
    const int pad_y = 5;
    const int x = (mgScreenWidth - w) >> 1;
    const int y = 22;
    DrawMenuFillBox(static_cast<float>(x - pad_x), static_cast<float>(y - pad_y), static_cast<float>(w + 2 * pad_x),
                    static_cast<float>(h + 2 * pad_y), 0x60, 0xC, 0xC, 0xC);
    mgTexManager.ReloadTexture(MenuArg.mes_tex_block, static_cast<sceVif1Packet *>(nullptr));
    font.SetColor(0x80, 0x68, 0x28, 0x80);
    font.SetPos(x, y);
    font.DrawDirect(font.str, font.pos_x, font.pos_y);
}

void ReaBackFloorBeforeLoopInit(int loop_no, INIT_LOOP_ARG &arg) {
    if (loop_no == LOOP_MENU) {
        return;
    }
    if (g_restored) {
        // A loaded back-floor save: kept through the title's own modes until the dungeon starts.
        if (loop_no != LOOP_DUNGEON) {
            return;
        }
        g_restored = false;
        NewFloor();
        if (arg.map_no == g_stage && g_depth > 0) {
            return;
        }
        CT_LOG_INFO(Dungeon, "rea: restored back floor dropped (map {} is not stage {})", arg.map_no, g_stage);
        ReaBackFloorReset();
        return;
    }
    if (loop_no != LOOP_DUNGEON) {
        ReaBackFloorReset();
        return;
    }
    NewFloor();
    if (g_pending) {
        g_pending = false;
        if (arg.map_no == g_stage) {
            ++g_depth;
            return;
        }
        ReaBackFloorReset();
        return;
    }
    if (g_depth > 0) {
        // Any other dungeon entry from a back floor: the floor's exit. Back to where the chain started.
        if (On() && arg.map_no == g_stage && g_origin_floor >= 0) {
            arg.floor_no = g_origin_floor;
        }
        ReaBackFloorReset();
    }
}
