#include "common.h"

#include "rea_backfloor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <set>
#include <utility>
#include <vector>

#include "dng_event.hpp"
#include "dng_main.hpp"
#include "monster.hpp"
#include "monster_memory.hpp"
#include "padcontrol.hpp"
#include "platform/config.hpp"
#include "rea_respawn.hpp"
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
// 0.0.0.33: entry spot, floor-local key, opened floors, stamina and the mimic boss.
std::set<std::pair<int, int>> g_opened;
std::vector<int>              g_chests;        // ordinary chests placed on this floor (box index)
bool                          g_setup = false; // spot and key source chosen for this floor
int                           g_frames = 0;    // field frames since the floor loaded
bool                          g_key = false;
int                           g_key_chest = -1;
CActiveMonster               *g_key_monster = nullptr;
int                           g_key_banner = 0;
bool                          g_spot_have = false;
float                         g_spot[4] = {};
bool                          g_spot_near = false;
float                         g_stamina = kReaStaminaMax;
int                           g_stamina_kills_seen = -1;
struct MimicState {
    CActiveMonster *monster = nullptr;
    bool            king = false;
    bool            aggro = false;
};
std::vector<MimicState> g_mimics;
bool                    g_boss_done = false;
int                     g_mimic_clock = 0;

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
        g_stamina = kReaStaminaMax;
        StartLedger();
    }
    g_pending = true;
}

void NewFloor() {
    g_chests.clear();
    g_setup = false;
    g_frames = 0;
    g_key = false;
    g_key_chest = -1;
    g_key_monster = nullptr;
    g_key_banner = 0;
    g_spot_have = false;
    g_spot_near = false;
    g_stamina_kills_seen = -1;
    g_mimics.clear();
    g_boss_done = false;
    g_mimic_clock = 0;
    g_money_seen = -1;
    g_jester_done = false;
    g_last_item = -1;
    g_last_num = 0;
}


bool PitOn() { return ReaMod(&Config::rea_backfloor_pit); }

bool Alive(const CActiveMonster *m) { return m != nullptr && m->state == ACTIVE_MONSTER_LIVE; }

bool StillActive(const CActiveMonster *m) {
    if (m == nullptr || ActiveMonster == nullptr) {
        return false;
    }
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        if (ActiveMonster->active[i] == m) {
            return Alive(m);
        }
    }
    return false;
}

int LiveMonsters() {
    int n = 0;
    for (int i = 0; ActiveMonster != nullptr && i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        n += Alive(ActiveMonster->active[i]) ? 1 : 0;
    }
    return n;
}

float Dist(const float *a, const float *b) {
    const float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

bool FindSpot(float *out, const float *player, float min_dist) {
    for (int attempt = 0; attempt < 32; ++attempt) {
        if (SearchMapFlatPosition(out, &AutoMapGen) == 0) {
            continue;
        }
        out[3] = 1.0f;
        if (Dist(out, player) >= min_dist && CheckObjectPutArea(out) != 0) {
            return true;
        }
    }
    return false;
}

CActiveMonster *PickKeyMonster() {
    std::vector<CActiveMonster *> pool;
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        CActiveMonster *m = ActiveMonster->active[i];
        if (Alive(m) && m->tbl != nullptr && m->tbl->boss == 0 &&
            !(m->monster_id >= MONSTER_ID_MIMIC_FIRST && m->monster_id <= MONSTER_ID_MIMIC_LAST)) {
            pool.push_back(m);
        }
    }
    return pool.empty() ? nullptr : pool[std::rand() % pool.size()];
}

CActiveMonster *SpawnAt(int monster_id, const float *at, float spread, bool capped = true) {
    if (ActiveMonster == nullptr || (capped && LiveMonsters() >= std::min(kReaMimicLiveCap, PortMonsterActiveLimit()))) {
        return nullptr;
    }
    const int refer = ActiveMonster->SearchBaseIndex(monster_id);
    if (refer < 0) {
        return nullptr;
    }
    float pos[4] = {at[0], at[1], at[2], 1.0f};
    if (spread > 0.0f) {
        const float a = static_cast<float>(std::rand() % 628) / 100.0f;
        float       tryp[4] = {at[0] + std::cos(a) * spread, at[1], at[2] + std::sin(a) * spread, 1.0f};
        if (CheckObjectPutArea(tryp) != 0) {
            pos[0] = tryp[0];
            pos[2] = tryp[2];
        }
    }
    ReaPurgeStaleEffectBases();
    float dir[4] = {0.0f, static_cast<float>(std::rand() % 628) / 100.0f, 0.0f, 0.0f};
    return ActiveMonster->SetActiveMonster(refer, pos, dir, -1);
}

void Enter(int stage, int floor) {
    Begin(stage, floor);
    INIT_LOOP_ARG arg;
    arg.map_no = stage;
    arg.floor_no = floor;
    arg.event_no = -1;
    NextLoop(LOOP_DUNGEON, arg);
    BattleAreaScene->pause_flag |= DNG_PAUSE_EXIT_HEAL;
    DngStatus.mode = DNG_STATUS_EXIT;
    CT_LOG_INFO(Dungeon, "rea: back floor {} under floor {} of stage {} (origin {})", g_depth + 1, floor, stage, g_origin_floor);
}

bool FreeEntry(int stage, int floor) { return g_depth == 0 && g_opened.count({stage, floor}) != 0; }

void UseEntry(int stage, int floor) {
    if (!FreeEntry(stage, floor)) {
        g_key = false;
    }
    if (g_depth == 0) {
        g_opened.insert({stage, floor});
    }
    Enter(stage, floor);
}

void SetupFloor(int stage, int floor, const float *player) {
    g_setup = true;
    g_spot_have = g_depth < kReaBackFloorDepthMax && FindSpot(g_spot, player, kReaSpotMinDistance);
    if (FreeEntry(stage, floor)) {
        CT_LOG_INFO(Dungeon, "rea: floor {} of stage {} has an opened back floor (free entry)", floor, stage);
    } else {
        // Back floors: the first ordinary chest. Main floors: a chest or a monster, 50/50.
        const bool chest = !g_chests.empty() && (g_depth > 0 || std::rand() % 2 == 0);
        if (chest) {
            g_key_chest = g_depth > 0 ? g_chests.front() : g_chests[std::rand() % g_chests.size()];
        } else {
            g_key_monster = PickKeyMonster();
        }
        if (g_key_chest < 0 && g_key_monster == nullptr && !g_chests.empty()) {
            g_key_chest = g_chests.front();
        }
    }
    if (ReaBackFloorMimicBossDue(g_depth)) {
        const auto [small_id, king_id] = ReaBackFloorMimicIds(stage);
        (void)small_id;
        float at[4];
        if (FindSpot(at, player, kReaSpotMinDistance)) {
            if (CActiveMonster *king = SpawnAt(king_id, at, 0.0f, false); king != nullptr) {
                g_mimics.push_back({king, true, false});
                CT_LOG_INFO(Dungeon, "rea: mimic boss {} on back floor {}", king_id, g_depth);
            }
        }
        g_boss_done = true;
    }
    CT_LOG_INFO(Dungeon, "rea: floor setup: spot {}, key chest {}, key monster {}", g_spot_have, g_key_chest,
                g_key_monster != nullptr);
}

void MimicTick(int stage) {
    if (g_mimics.empty() || ++g_mimic_clock < kReaMimicPeriodFrames) {
        return;
    }
    g_mimic_clock = 0;
    const auto [small_id, king_id] = ReaBackFloorMimicIds(stage);
    (void)king_id;
    const std::size_t count = g_mimics.size();
    for (std::size_t i = 0; i < count; ++i) {
        MimicState &m = g_mimics[i];
        if (!StillActive(m.monster)) {
            m.monster = nullptr;
            continue;
        }
        if (m.king && !m.aggro) {
            m.aggro = m.monster->target_dist <= kReaMimicAggroDistance || m.monster->life < m.monster->max_life;
        }
        if ((m.king && !m.aggro) || std::rand() % 2 != 0) {
            continue;
        }
        float at[4];
        m.monster->GetPosition(at);
        if (CActiveMonster *child = SpawnAt(small_id, at, 40.0f); child != nullptr) {
            g_mimics.push_back({child, false, true});
        }
    }
    std::erase_if(g_mimics, [](const MimicState &m) { return m.monster == nullptr; });
}

void StaminaTick() {
    if (g_depth <= 0) {
        return;
    }
    const int live = LiveMonsters();
    if (g_stamina_kills_seen >= 0 && live < g_stamina_kills_seen) {
        g_stamina = std::min(kReaStaminaMax, g_stamina + kReaStaminaPerKill * (g_stamina_kills_seen - live));
    }
    g_stamina_kills_seen = live;
    g_stamina = ReaBackFloorStaminaStep(g_stamina);
    if (g_stamina <= 0.0f && g_frames % 60 == 0) {
        if (CBattleCharaInfo *info = GetBattleCharaInfo(); info != nullptr && info->GetNowHp_i() > 1) {
            info->AddHp_Point(-std::max(1.0f, info->GetMaxHp_i() * 0.02f), 1.0f);
        }
    }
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
    return !g_opened.empty() || std::any_of(std::begin(g_clears), std::end(g_clears), [](int c) { return c > 0; });
}

void ReaBackFloorExport(ReaBackFloorSave &save, bool with_chain) {
    save = {};
    for (int i = 0; i < kReaBackFloorDungeons; ++i) {
        save.clears[i] = g_clears[i];
    }
    save.opened.assign(g_opened.begin(), g_opened.end());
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
    g_opened.clear();
    if (save != nullptr) {
        g_opened.insert(save->opened.begin(), save->opened.end());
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


int ReaBackFloorRareChance(int depth) { return depth <= 0 ? 0 : std::min(kReaRareChanceMax, kReaRareChancePerDepth * depth); }

bool ReaBackFloorMimicBossDue(int depth) { return depth >= kReaMimicBossDepth; }

std::pair<int, int> ReaBackFloorMimicIds(int stage) {
    static constexpr std::pair<int, int> kIds[kReaBackFloorDungeons] = {{245, 246}, {247, 248}, {249, 250}, {251, 252},
                                                                         {253, 254}, {261, 262}, {263, 264}};
    return kIds[std::clamp(stage, 0, kReaBackFloorDungeons - 1)];
}

float ReaBackFloorStaminaStep(float stamina) { return std::max(0.0f, stamina - kReaStaminaMax / kReaStaminaFrames); }

std::string ReaBackFloorStatusText(int depth, float stamina, bool key) {
    std::string text = ReaBackFloorHudText(depth);
    if (depth > 0) {
        text += std::format("   Stamina {}", static_cast<int>(std::ceil(stamina)));
    }
    if (key) {
        text += text.empty() ? "Back Floor Key" : "   Key";
    }
    return text;
}

bool ReaBackFloorOpened(int stage, int floor) { return g_opened.count({stage, floor}) != 0; }
void ReaBackFloorMarkOpened(int stage, int floor) { g_opened.insert({stage, floor}); }
bool ReaBackFloorHasKey() { return g_key; }
void ReaBackFloorTestGiveKey(bool have) { g_key = have; }
void ReaBackFloorTestUseEntry(int stage, int floor) {
    if (!FreeEntry(stage, floor)) {
        g_key = false;
    }
    if (g_depth == 0) {
        g_opened.insert({stage, floor});
    }
}

void ReaBackFloorChestPlaced(int index, int flags, int item0) {
    if ((flags & 1) == 0 && (flags & kReaChestMimic) == 0 && item0 > 0) {
        g_chests.push_back(index);
    }
}

float ReaBackFloorStamina() { return g_stamina; }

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
    if (stage < 0 || BattleAreaScene == nullptr || BattleAreaScene->boss_map != 0 || DngStatus.mode != DNG_STATUS_FIELD) {
        g_fall.have = false;
        return;
    }
    const int floor = DngSaveDataDungeon->floor_id[stage];
    float     pos[4];
    MainChara__2->GetPosition(pos);
    ++g_frames;
    if (!g_setup) {
        if (g_frames < kReaSetupDelayFrames) {
            return;
        }
        SetupFloor(stage, floor, pos);
    }
    if (g_key_banner > 0) {
        --g_key_banner;
    }
    // The key: its chest opened, or its monster gone.
    if (!g_key && g_key_chest >= 0 && TreasureBoxMan != nullptr &&
        TreasureBoxMan->box[g_key_chest].state != TREASURE_BOX_STATE_UNOPENED) {
        g_key = true;
        g_key_chest = -1;
        g_key_banner = 180;
        CT_LOG_INFO(Dungeon, "rea: back-floor key from a chest");
    }
    if (!g_key && g_key_monster != nullptr && !StillActive(g_key_monster)) {
        g_key = true;
        g_key_monster = nullptr;
        g_key_banner = 180;
        CT_LOG_INFO(Dungeon, "rea: back-floor key from a monster");
    }
    StaminaTick();
    MimicTick(stage);
    const bool can_enter = g_depth < kReaBackFloorDepthMax && (g_key || FreeEntry(stage, floor));
    g_spot_near = g_spot_have && Dist(pos, g_spot) <= kReaSpotUseDistance;
    if (g_spot_near && can_enter && PadCtrl.Btn(PAD_BTN_CONFIRM)) {
        UseEntry(stage, floor);
        return;
    }
    // game.rea_backfloor_pit: falling off the floor is the other way in, with the same key.
    if (!PitOn() || !can_enter) {
        g_fall.have = false;
        return;
    }
    if (!ReaBackFloorFallStep(g_fall, pos[1])) {
        return;
    }
    UseEntry(stage, floor);
}

namespace {
// 0.0.0.35a: corner = true is the slim status plate (Rick 7:46 PM): top-right against the top edge, clear of the
// HP numbers, tighter padding and a 50% more opaque black (0x60 -> 0x90). A DC1-style floor plate is R-HUD1.
void DrawPlate(const std::string &text, int y, int r, int g, int b, bool corner = false) {
    std::string copy = text;
    CMenuFont   font;
    int         w = 0;
    int         h = 0;
    font.SetStr(copy.data());
    font.CalcDrawWH(font.str, &w, &h);
    const int pad_x = corner ? 6 : 12;
    const int pad_y = corner ? 2 : 5;
    const int x = corner ? mgScreenWidth - w - pad_x - 10 : (mgScreenWidth - w) >> 1;
    DrawMenuFillBox(static_cast<float>(x - pad_x), static_cast<float>(y - pad_y), static_cast<float>(w + 2 * pad_x),
                    static_cast<float>(h + 2 * pad_y), corner ? 0x90 : 0x60, 0xC, 0xC, 0xC);
    mgTexManager.ReloadTexture(MenuArg.mes_tex_block, static_cast<sceVif1Packet *>(nullptr));
    font.SetColor(r, g, b, 0x80);
    font.SetPos(x, y);
    font.DrawDirect(font.str, font.pos_x, font.pos_y);
}
} // namespace

void ReaBackFloorDrawHud() {
    if (!On() || PortLoopNo != LOOP_DUNGEON || MenuPosData != nullptr || !PortDungeonFieldControl()) {
        return;
    }
    const int depth = ReaBackFloorDepth();
    if (const std::string text = ReaBackFloorStatusText(depth, g_stamina, g_key); !text.empty()) {
        // Retail look: the menus' dark fill box under the menu font in the gold the floor lists use.
        DrawPlate(text, 4, 0x80, 0x68, 0x28, true);
    }
    if (g_key_banner > 0) {
        DrawPlate("Got a Back Floor Key", 52, 0x80, 0x40, 0x70);
    } else if (g_spot_near) {
        const bool free = DngSaveDataDungeon != nullptr && FreeEntry(DngSaveDataDungeon->stage_id, DngSaveDataDungeon->floor_id[DngSaveDataDungeon->stage_id]);
        DrawPlate(g_key || free ? "Enter the back floor" : "A Back Floor Key opens this", 52, 0x80, 0x40, 0x70);
    }
    // The pink "?" over the entry spot.
    if (g_spot_have) {
        float world[4] = {g_spot[0], g_spot[1] - 30.0f, g_spot[2], 1.0f};
        int   screen[4];
        if (mgTransWorldScreen(screen, world)) {
            std::string mark = "?";
            CMenuFont   font;
            font.SetStr(mark.data());
            mgTexManager.ReloadTexture(MenuArg.mes_tex_block, static_cast<sceVif1Packet *>(nullptr));
            font.SetColor(0x80, 0x38, 0x68, 0x80);
            font.SetPos(screen[0] / 16, screen[1] / 16);
            font.DrawDirect(font.str, font.pos_x, font.pos_y);
        }
    }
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
