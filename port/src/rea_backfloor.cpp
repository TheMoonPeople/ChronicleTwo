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
#include "save_json.hpp"
#include "savedatadungeon.hpp"
#include "scenesnd.hpp"
#include "userdata.hpp"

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
int            g_clears[kReaBackFloorDungeons] = {};
int            g_ledger_money = -1; // -1: no ledger
ReaItemCounts  g_ledger_items;
bool           g_dead = false;
int            g_money_seen = -1;

bool On() { return ReaMod(&Config::rea_backfloors); }

// Shared by the game and the tests: arm a fresh copy of floor on stage.
ReaItemCounts InventoryCounts() {
    ReaItemCounts counts;
    auto *save = GetSaveData();
    if (save == nullptr) {
        return counts;
    }
    for (const auto &used : save->user_data.used_data) {
        if (used.used_type != USED_ITEM_TYPE_ITEM || used.item_no <= 0 || used.item_type == ITEM_DATA_KEY_ITEM) {
            continue;
        }
        auto it = std::lower_bound(counts.begin(), counts.end(), std::pair<int, int>{used.item_no, 0},
                                   [](const auto &a, const auto &b) { return a.first < b.first; });
        if (it == counts.end() || it->first != used.item_no) {
            it = counts.insert(it, {used.item_no, 0});
        }
        it->second += std::max<int>(1, used.data.item.num);
    }
    return counts;
}

void StartLedger() {
    if (auto *save = GetSaveData(); save != nullptr) {
        g_ledger_money = save->user_data.money;
        g_ledger_items = InventoryCounts();
    }
}

void ApplyDeathLoss() {
    auto *save = GetSaveData();
    if (save == nullptr || g_ledger_money < 0) {
        return;
    }
    const int money_loss = ReaBackFloorMoneyLoss(g_ledger_money, save->user_data.money);
    save->user_data.money -= money_loss;
    int lost_items = 0;
    for (auto [item_no, lose] : ReaBackFloorDeathLoss(g_ledger_items, InventoryCounts())) {
        for (auto &used : save->user_data.used_data) {
            if (lose <= 0) {
                break;
            }
            if (used.used_type != USED_ITEM_TYPE_ITEM || used.item_no != item_no || used.item_type == ITEM_DATA_KEY_ITEM) {
                continue;
            }
            const int have = std::max<int>(1, used.data.item.num);
            const int take = std::min(have, lose);
            lose -= take;
            lost_items += take;
            if (take >= have) {
                used.Init();
            } else {
                used.data.item.num = static_cast<s16>(have - take);
            }
        }
    }
    CT_LOG_INFO(Dungeon, "rea: died on back floor {}: lost {} Gilda and {} items", g_depth, money_loss, lost_items);
}

void Reached(int stage) {
    if (stage < 0 || stage >= kReaBackFloorDungeons) {
        return;
    }
    ++g_clears[stage];
    if (!ReaBackFloorUnlockDue(g_clears[stage]) || DngSaveDataDungeon == nullptr) {
        return;
    }
    std::vector<int> flags;
    for (int i = 0; DngSaveDataDungeon->GetFloorInfoPtr(stage, i) != nullptr; ++i) {
        flags.push_back(DngSaveDataDungeon->GetFloorInfoPtr(stage, i)->flag);
    }
    if (const int floor = ReaBackFloorUnlockTarget(flags); floor >= 0) {
        DngSaveDataDungeon->GetFloorInfoPtr(stage, floor)->flag |= DNG_FLOOR_FLAG_OPEN;
        CT_LOG_INFO(Dungeon, "rea: {} back floors in stage {} opened floor {}", g_clears[stage], stage, floor);
    }
}

void Begin(int stage, int floor) {
    if (g_depth == 0) {
        g_origin_floor = floor;
        g_stage = stage;
        StartLedger();
    }
    g_pending = true;
}

void NewFloor() {
    g_money_seen = -1;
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

float ReaBackFloorRewardScale() { return ReaBackFloorDepth() > 0 ? kReaBackFloorRewardScale : 1.0f; }

ReaItemCounts ReaBackFloorDeathLoss(const ReaItemCounts &start, const ReaItemCounts &now) {
    ReaItemCounts loss;
    for (const auto &[item_no, count] : now) {
        int before = 0;
        for (const auto &s : start) {
            if (s.first == item_no) {
                before = s.second;
            }
        }
        if (const int lose = std::max(0, count - before) / 2; lose > 0) {
            loss.push_back({item_no, lose});
        }
    }
    return loss;
}

int ReaBackFloorMoneyLoss(int start, int now) { return std::max(0, now - start) / 2; }

bool ReaBackFloorUnlockDue(int clears) { return clears > 0 && clears % kReaBackFloorClearsPerUnlock == 0; }

int ReaBackFloorUnlockTarget(const std::vector<int> &floor_flags) {
    for (int i = 0; i + 1 < static_cast<int>(floor_flags.size()); ++i) {
        if ((floor_flags[i] & DNG_FLOOR_FLAG_OPEN) == 0) {
            return i;
        }
    }
    return -1;
}

int ReaBackFloorMonsterFloor(int floor, int depth, int last_main) {
    if (depth <= 0 || floor >= last_main) {
        return floor;
    }
    return std::min(floor + depth, last_main);
}

int ReaBackFloorClears(int stage) { return stage >= 0 && stage < kReaBackFloorDungeons ? g_clears[stage] : 0; }

bool ReaBackFloorHasSaveState(bool with_chain) {
    if (with_chain && ReaBackFloorDepth() > 0) {
        return true;
    }
    return std::any_of(std::begin(g_clears), std::end(g_clears), [](int c) { return c > 0; });
}

void ReaBackFloorExport(ReaBackFloorSave &save, bool with_chain) {
    save = {};
    for (int i = 0; i < kReaBackFloorDungeons; ++i) {
        save.clears[i] = g_clears[i];
    }
    if (with_chain && ReaBackFloorDepth() > 0) {
        save.depth = g_depth;
        save.origin = g_origin_floor;
        save.stage = g_stage;
        save.ledger_money = g_ledger_money;
        save.ledger_items = g_ledger_items;
    }
}

void ReaBackFloorImportProgress(const ReaBackFloorSave *save) {
    for (int i = 0; i < kReaBackFloorDungeons; ++i) {
        g_clears[i] = save != nullptr ? std::max(0, save->clears[i]) : 0;
    }
}

void ReaBackFloorRestoreLedger(int money, const ReaItemCounts &items) {
    if (g_depth > 0 && money >= 0) {
        g_ledger_money = money;
        g_ledger_items = items;
    }
}

void ReaBackFloorTestReached(int stage) { Reached(stage); }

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
    g_ledger_money = -1;
    g_ledger_items.clear();
    g_dead = false;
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
    StartLedger(); // replaced by the save's own ledger in memcard.cpp when it has one
    CT_LOG_INFO(Dungeon, "rea: restored back floor {} (stage {}, origin floor {})", g_depth, g_stage, g_origin_floor);
}

void ReaBackFloorTestBegin(int stage, int floor) { Begin(stage, floor); }

void ReaBackFloorFloorLoaded() { g_fall = {}; }

void ReaBackFloorTick() {
    if (On() && g_depth > 0 && MainChara__2 != nullptr && DngStatus.mode == DNG_STATUS_FIELD) {
        if (CBattleCharaInfo *info = GetBattleCharaInfo(); info != nullptr) {
            g_dead = info->GetNowHp_i() <= 0;
        }
        // 1.5x Gilda: half again of every gain on a back floor.
        if (auto *save = GetSaveData(); save != nullptr) {
            int &money = save->user_data.money;
            if (g_money_seen >= 0 && money > g_money_seen) {
                money = std::min(999999, money + (money - g_money_seen) / 2);
            }
            g_money_seen = money;
        }
    }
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
    if (g_depth > 0 && g_dead) {
        ApplyDeathLoss();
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
            Reached(g_stage);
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
