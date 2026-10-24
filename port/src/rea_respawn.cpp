#include "common.h"

#include "rea_respawn.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>

#include "dng_event.hpp"
#include "dng_event_port.hpp"
#include "dng_main.hpp"
#include "effscript.hpp"
#include "log/log.hpp"
#include "mainloop_port.hpp"
#include "mg_math.hpp"
#include "monster.hpp"
#include "monster_memory.hpp"
#include "rea_difficulty.hpp"
#include "rea_mod.hpp"

namespace {

struct SlotState {
    const CActiveMonster *monster = nullptr; // the monster this state belongs to (slot pointer at roll time)
    bool                  live = false;
    bool                  respawned = false;
    ReaMobClass           mob_class = ReaMobClass::None;
    int                   nesting_gen = 0;
    int                   refer = -1;
    int                   idle = 0; // frames left pinned in place, harmless
    float                 pos[4] = {};
};

std::array<SlotState, MONSTER_ACTIVE_MAX> g_slots;
std::vector<int>                          g_native_ids;
std::vector<int>                          g_foreign_ids;
int  g_ticks_since_load = 0;
int  g_ticks_since_wave = 0;
int  g_floor_respawns = 0;
bool g_floor_ready = false;

bool Alive(const CActiveMonster *monster) { return monster != nullptr && monster->state == ACTIVE_MONSTER_LIVE; }

int Roll(int limit) { return limit <= 0 ? 0 : std::rand() % limit; }

bool Skippable(int id) {
    if (id < 0 || (id >= MONSTER_ID_MIMIC_FIRST && id <= MONSTER_ID_MIMIC_LAST)) {
        return true;
    }
    BASE_MONSTER_TBL *tbl = ActiveMonster ? ActiveMonster->GetReferPtr2(id) : nullptr;
    return tbl == nullptr || tbl->boss != 0;
}

void ApplyClass(CActiveMonster *monster, ReaMobClass mob_class) {
    if (monster == nullptr || mob_class == ReaMobClass::None || monster->tbl == nullptr || monster->tbl->boss != 0) {
        return;
    }
    const long long life = static_cast<long long>(monster->max_life) * ReaMobClassLifePercent(mob_class) / 100;
    monster->max_life = monster->life = static_cast<s32>(life > 999999 ? 999999 : life);
    if (mob_class == ReaMobClass::Legendary) {
        monster->reward_exp *= 5;
        monster->reward_money *= 5;
    } else if (mob_class == ReaMobClass::Elite) {
        monster->reward_exp *= 2;
        monster->reward_money *= 2;
    }
    // Tint (PalletAnime colour pulse on the last pallet, looping).
    auto &pallet = monster->pallet[ACTION_PALLET_MAX - 1];
    switch (mob_class) {
    case ReaMobClass::Elite: pallet.SetAnim(0xA0, 0x90, 0x20, 1, 0x3C, -1); break;     // gold
    case ReaMobClass::Legendary: pallet.SetAnim(0xC0, 0x60, 0x00, 1, 0x3C, -1); break; // orange
    case ReaMobClass::Berserker:
        monster->gekirin = 0.0f;
        monster->gekirin_time = 30000;
        monster->pallet[1].SetAnim(0xC8, 0xC8, 0x80, 1, 0x1E, -1);
        break;
    case ReaMobClass::NestingDoll: pallet.SetAnim(0x60, 0x20, 0xA0, 1, 0x3C, -1); break; // violet
    case ReaMobClass::Cluster: pallet.SetAnim(0x20, 0xA0, 0x60, 1, 0x3C, -1); break;     // green
    default: break;
    }
    CT_LOG_INFO(Dungeon, "rea: mob class {} on monster {} (life {})", ReaMobClassName(mob_class), monster->monster_id, monster->max_life);
}

// Keeps a class's attack (and the berserker's rage) in force; the retail rage end resets attack to the table value.
void MaintainClass(CActiveMonster *monster, ReaMobClass mob_class) {
    if (mob_class == ReaMobClass::None || monster->tbl == nullptr || monster->tbl->boss != 0) {
        return;
    }
    if (mob_class == ReaMobClass::Berserker && monster->gekirin_time < 600) {
        monster->gekirin = 0.0f;
        monster->gekirin_time = 30000;
    }
    const float rage = monster->gekirin_time > 0 ? 1.3f : 1.0f;
    const float value = rage * ReaMobStat(monster->tbl->attack) * ReaMobClassAttackPercent(mob_class) / 100.0f;
    monster->attack = static_cast<u16>(value > 65535.0f ? 65535.0f : value);
}

int SlotOf(const CActiveMonster *monster) {
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        if (ActiveMonster->active[i] == monster) {
            return i;
        }
    }
    return -1;
}

CActiveMonster *Place(int refer, float *pos, ReaMobClass mob_class, int gen, bool respawn) {
    ReaPurgeStaleEffectBases();
    float dir[4] = {0.0f, static_cast<float>(Roll(628)) / 100.0f, 0.0f, 0.0f};
    CActiveMonster *monster = ActiveMonster->SetActiveMonster(refer, pos, dir, -1);
    if (monster == nullptr) {
        return nullptr;
    }
    const int slot = SlotOf(monster);
    if (slot >= 0) {
        auto &state = g_slots[slot];
        state = {};
        state.monster = monster;
        state.live = true;
        state.respawned = respawn;
        state.mob_class = mob_class;
        state.nesting_gen = gen;
        state.refer = refer;
    }
    ApplyClass(monster, mob_class);
    if (gen > 0) {
        // Spawned from another enemy (nesting doll): no stun, a short idle.
        if (slot >= 0 && ReaSpawnDaze()) {
            monster->GetPosition(g_slots[slot].pos);
            g_slots[slot].idle = kReaSpawnIdleFrames;
        }
    } else if (respawn && ReaSpawnDaze() && (monster->attrib & MONSTER_ATTRIB_NO_DAMAGE) == 0) {
        monster->req_prog = MONSTER_PROG_PIYORI;
        monster->piyori_time = kReaSpawnDazeFrames;
    }
    return monster;
}

bool FindSpawnPoint(float *pos, const float *player) {
    for (int attempt = 0; attempt < 24; ++attempt) {
        if (SearchMapFlatPosition(pos, &AutoMapGen) == 0) {
            continue;
        }
        pos[3] = 1.0f;
        float p[4] = {player[0], player[1], player[2], 1.0f};
        if (mgDistVector(p, pos) >= kReaRespawnMinDistance && CheckObjectPutArea(pos) != 0) {
            return true;
        }
    }
    return false;
}

void Wave() {
    if (MainChara__2 == nullptr || BattleAreaScene == nullptr || BattleAreaScene->boss_map != 0) {
        return;
    }
    const bool foreign = ReaMod(&Config::rea_respawn_foreign) && !g_foreign_ids.empty();
    const auto &pool = foreign ? g_foreign_ids : g_native_ids;
    if (pool.empty()) {
        return;
    }
    int alive = 0;
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        alive += Alive(ActiveMonster->active[i]) ? 1 : 0;
    }
    const int cap = std::min(kReaRespawnSlotCap, PortMonsterActiveLimit());
    int       count = ReaRespawnWaveSize(g_ticks_since_load, g_ticks_since_wave, alive, cap, g_floor_respawns, 1 + Roll(4));
    if (count <= 0) {
        return;
    }
    g_ticks_since_wave = 0;
    float player[4];
    MainChara__2->GetPosition(player);
    const bool classes = ReaMod(&Config::rea_mob_classes);
    int        placed = 0;
    for (int n = 0; n < count; ++n) {
        const int id = pool[Roll(static_cast<int>(pool.size()))];
        const int refer = ActiveMonster->SearchBaseIndex(id);
        float     pos[4];
        if (refer < 0 || !FindSpawnPoint(pos, player)) {
            continue;
        }
        const ReaMobClass mob_class = classes ? ReaMobClassForRoll(Roll(1000), true) : ReaMobClass::None;
        if (mob_class == ReaMobClass::Cluster) {
            // Cluster: 3-5 of the same monster close together.
            const int members = 3 + Roll(3);
            for (int m = 0; m < members && g_floor_respawns + placed < kReaRespawnFloorTotal; ++m) {
                float at[4] = {pos[0] + static_cast<float>(Roll(161) - 80), pos[1], pos[2] + static_cast<float>(Roll(161) - 80), 1.0f};
                if (CheckObjectPutArea(at) == 0) {
                    at[0] = pos[0];
                    at[2] = pos[2];
                }
                placed += Place(refer, at, ReaMobClass::Cluster, 0, true) ? 1 : 0;
            }
        } else {
            placed += Place(refer, pos, mob_class, 0, true) ? 1 : 0;
        }
    }
    if (placed > 0) {
        DngMainScene->battle_area.battle_clear = false;
    }
    g_floor_respawns += placed;
    CT_LOG_INFO(Dungeon, "rea: respawn wave placed {} ({} pool, floor total {})", placed, foreign ? "foreign" : "native", g_floor_respawns);
}

} // namespace

void ReaRespawnFloorLoaded() {
    g_slots.fill({});
    g_native_ids.clear();
    g_foreign_ids.clear();
    g_ticks_since_load = 0;
    g_ticks_since_wave = 0;
    g_floor_respawns = 0;
    g_floor_ready = true;
    if (ActiveMonster == nullptr || DngSaveDataDungeon == nullptr) {
        return;
    }
    const auto &locate = ActiveMonster->locate;
    for (int i = 0; i < locate.num; ++i) {
        const int id = locate.monster_id[i];
        if (!Skippable(id) && ActiveMonster->SearchBaseIndex(id) >= 0) {
            g_native_ids.push_back(id);
        }
    }
    if (!ReaMod(&Config::rea_respawns) || !ReaMod(&Config::rea_respawn_foreign)) {
        return;
    }
    // 22e: respawned monsters come only from other dungeons' pools. Candidates: the same floor number of every
    // other dungeon (falling back to its floor 1), skipping bosses, mimics and kinds already loaded.
    const int        stage = DngSaveDataDungeon->stage_id;
    const int        floor = DngSaveDataDungeon->floor_id[stage];
    std::vector<int> candidates;
    for (int dungeon = 0; dungeon < 8; ++dungeon) {
        if (dungeon == stage) {
            continue;
        }
        auto ids = PortFloorMonsterIds(dungeon, floor);
        if (ids.empty()) {
            ids = PortFloorMonsterIds(dungeon, 1);
        }
        for (const int id : ids) {
            if (!Skippable(id) && ActiveMonster->SearchBaseIndex(id) < 0) {
                candidates.push_back(id);
            }
        }
    }
    mgCMemory *memory = DngMainScene ? DngMainScene->GetStack(3) : nullptr;
    for (int attempt = 0; attempt < 6 && memory != nullptr && !candidates.empty() &&
                          static_cast<int>(g_foreign_ids.size()) < kReaForeignKindsMax;
         ++attempt) {
        // Keep a quarter of the monster stack free for the floor's own needs.
        if (memory->stack_size - memory->stack_used < memory->stack_size / 4) {
            CT_LOG_INFO(Dungeon, "rea: foreign respawn pool stopped, monster stack {}/{} used", memory->stack_used, memory->stack_size);
            break;
        }
        const int pick = Roll(static_cast<int>(candidates.size()));
        const int id = candidates[pick];
        candidates.erase(candidates.begin() + pick);
        if (ActiveMonster->SearchBaseIndex(id) >= 0) {
            continue;
        }
        ActiveMonster->EntryRefer(id, memory);
        if (ActiveMonster->SearchBaseIndex(id) >= 0) {
            g_foreign_ids.push_back(id);
            CT_LOG_INFO(Dungeon, "rea: foreign respawn kind {} loaded (stack {}/{})", id, memory->stack_used, memory->stack_size);
        }
    }
}

void ReaRespawnTick() {
    if (!g_floor_ready || ActiveMonster == nullptr || !PortDungeonFieldControl()) {
        return;
    }
    ++g_ticks_since_load;
    ++g_ticks_since_wave;
    const bool classes = ReaMod(&Config::rea_mob_classes);
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        CActiveMonster *monster = ActiveMonster->active[i];
        auto           &state = g_slots[i];
        if (Alive(monster)) {
            if (!state.live || state.monster != monster) {
                // A monster the floor placed itself: roll its class once.
                state = {};
                state.monster = monster;
                state.live = true;
                state.refer = -1;
                if (classes) {
                    state.mob_class = ReaMobClassForRoll(Roll(1000), false);
                    ApplyClass(monster, state.mob_class);
                }
                if (ReaSpawnDaze()) {
                    if (g_ticks_since_load <= 2) {
                        // The floor's own population: the same 1 s spawn daze (replaces the floor-load pause).
                        if ((monster->attrib & MONSTER_ATTRIB_NO_DAMAGE) == 0) {
                            monster->req_prog = MONSTER_PROG_PIYORI;
                            monster->piyori_time = kReaSpawnDazeFrames;
                        }
                    } else {
                        // Mid-floor spawn the game made itself (mimic, chest, script): no stun, a short idle.
                        monster->GetPosition(state.pos);
                        state.idle = kReaSpawnIdleFrames;
                    }
                }
            }
            if (state.idle > 0) {
                --state.idle;
                monster->SetPosition(state.pos);
                MaintainClass(monster, state.mob_class);
                monster->attack = 0;
                continue;
            }
            monster->GetPosition(state.pos);
            MaintainClass(monster, state.mob_class);
            continue;
        }
        if (state.live) {
            // It died. Nesting doll: split into a copy with a halving chance per generation.
            const SlotState dead = state;
            state = {};
            if (classes && dead.mob_class == ReaMobClass::NestingDoll && monster != nullptr && Roll(100) < ReaNestingChancePercent(dead.nesting_gen)) {
                const int refer = ActiveMonster->SearchBaseIndex(monster->monster_id);
                float     pos[4] = {dead.pos[0], dead.pos[1], dead.pos[2], 1.0f};
                if (refer >= 0) {
                    Place(refer, pos, ReaMobClass::NestingDoll, dead.nesting_gen + 1, dead.respawned);
                    DngMainScene->battle_area.battle_clear = false;
                }
            }
        }
    }
    if (ReaMod(&Config::rea_respawns)) {
        Wave();
    }
}

bool ReaRespawnIsRespawned(const CActiveMonster *monster) {
    if (monster == nullptr) {
        return false;
    }
    for (const auto &state : g_slots) {
        if (state.monster == monster && state.live) {
            return state.respawned;
        }
    }
    return false;
}

bool ReaRespawnBlueMarkers() { return ReaMod(&Config::rea_respawns) && ReaMod(&Config::rea_respawn_blue_markers); }

int ReaRespawnWaveSize(int ticks_since_load, int ticks_since_wave, int alive, int slot_cap, int floor_total, int want) {
    if (ticks_since_load < kReaRespawnGraceTicks || ticks_since_wave < kReaRespawnIntervalTicks) {
        return 0;
    }
    const int room = std::min(slot_cap - alive, kReaRespawnFloorTotal - floor_total);
    return room <= 0 ? 0 : std::min(room, want);
}

ReaMobClass ReaMobClassForRoll(int roll, bool allow_cluster) {
    if (roll < 10) {
        return ReaMobClass::Legendary;
    }
    if (roll < 60) {
        return ReaMobClass::Elite;
    }
    if (roll < 100) {
        return ReaMobClass::Berserker;
    }
    if (roll < 130) {
        return ReaMobClass::NestingDoll;
    }
    if (allow_cluster && roll < 170) {
        return ReaMobClass::Cluster;
    }
    return ReaMobClass::None;
}

const char *ReaMobClassName(ReaMobClass mob_class) {
    switch (mob_class) {
    case ReaMobClass::Elite: return "Elite";
    case ReaMobClass::Legendary: return "Legendary";
    case ReaMobClass::Berserker: return "Berserker";
    case ReaMobClass::Cluster: return "Cluster";
    case ReaMobClass::NestingDoll: return "Nesting doll";
    default: return "None";
    }
}

int ReaMobClassLifePercent(ReaMobClass mob_class) {
    switch (mob_class) {
    case ReaMobClass::Elite: return 200;
    case ReaMobClass::Legendary: return 500;
    default: return 100;
    }
}

int ReaMobClassAttackPercent(ReaMobClass mob_class) {
    switch (mob_class) {
    case ReaMobClass::Elite: return 200;
    case ReaMobClass::Legendary: return 300;
    default: return 100;
    }
}

int ReaNestingChancePercent(int gen) { return gen < 0 ? 100 : (gen > 6 ? 0 : 100 >> gen); }

bool ReaEffectBaseValid(const void *base, int base_no, const unsigned char *stack, int stack_used_qw, int def_count) {
    if (base == nullptr || stack == nullptr || base_no < 0 || base_no >= def_count) {
        return false;
    }
    const auto *p = static_cast<const unsigned char *>(base);
    return p >= stack && p < stack + static_cast<size_t>(stack_used_qw) * 16;
}

int ReaPurgeStaleEffectBases() {
    if (FxScriptMan == nullptr || DngMainScene == nullptr) {
        return 0;
    }
    mgCMemory *memory = DngMainScene->GetStack(3);
    if (memory == nullptr) {
        return 0;
    }
    int dropped = 0;
    for (int i = 0; i < EFF_SPT_BASE_MAX; ++i) {
        EFF_SPT_BASE *base = FxScriptMan->base[i];
        if (base == nullptr) {
            continue;
        }
        // Monster-level (3) bases belong to the dungeon monster stack; one outside its used part, or naming no
        // effect row, was left behind when an event rebuilt that stack. Other levels keep their own memory.
        const bool inside = ReaEffectBaseValid(base, 0, memory->stack_bytes, memory->stack_used, 1);
        if (inside ? ReaEffectBaseValid(base, base->base_no, memory->stack_bytes, memory->stack_used, EFF_SPT_BASE_DEF_NUM)
                   : base->level != 3) {
            continue;
        }
        CT_LOG_WARN(Dungeon, "rea: dropped stale effect base slot {} (base_no {})", i, base->base_no);
        FxScriptMan->base[i] = nullptr;
        ++dropped;
    }
    return dropped;
}
