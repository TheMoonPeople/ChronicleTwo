#include "common.h"

#include "rea_backfloor.hpp"

#include <algorithm>
#include <cmath>

#include "dng_main.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "mainloop_port.hpp"
#include "rea_mod.hpp"
#include "savedata.hpp"
#include "scenesnd.hpp"

namespace {

int            g_depth = 0;
int            g_origin_floor = -1;
int            g_stage = -1;
bool           g_pending = false;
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

int ReaBackFloorDepth() { return On() ? g_depth : 0; }

void ReaBackFloorReset() {
    g_depth = 0;
    g_origin_floor = -1;
    g_stage = -1;
    g_pending = false;
    g_fall = {};
}

void ReaBackFloorTestBegin(int stage, int floor) { Begin(stage, floor); }

void ReaBackFloorFloorLoaded() { g_fall = {}; }

void ReaBackFloorTick() {
    if (!On() || g_pending || MainChara__2 == nullptr || DngSaveDataDungeon == nullptr || !PortDungeonFieldControl()) {
        g_fall.have = false;
        return;
    }
    const int stage = DngSaveDataDungeon->stage_id;
    if (stage != kReaBackFloorStage || BattleAreaScene == nullptr || BattleAreaScene->boss_map != 0 || DngStatus.mode == DNG_STATUS_EXIT) {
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
    CT_LOG_INFO(Dungeon, "rea: back floor {} under floor {} (origin {})", g_depth + 1, floor, g_origin_floor);
}

void ReaBackFloorBeforeLoopInit(int loop_no, INIT_LOOP_ARG &arg) {
    if (loop_no == LOOP_MENU) {
        return;
    }
    if (loop_no != LOOP_DUNGEON) {
        ReaBackFloorReset();
        return;
    }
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
