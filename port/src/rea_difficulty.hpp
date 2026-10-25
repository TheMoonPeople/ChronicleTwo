#pragma once

#include "rea_roguelike.hpp"

// REA mod (PC port) 0.0.0.23b: the PS2 ISO mod difficulty changes (0.0.0.6, 0.0.0.14r, 0.0.0.15, 0.0.0.20, 22e)
// with their PS2 numbers. scripts/port/unit_copy.py splices the calls into the retail copies of monster.cpp,
// actionchara.cpp and runscript_opcodes.cpp at copy time; ps2/src stays untouched. Every helper falls back to
// the retail value while its game.rea_* key (or game.rea_mod) is off.

// 0.0.0.6 (game.rea_mob_stats_125): v = (5v + 2) >> 2, clamped to 0x7fff, for monster life, attack and defence.
int ReaMobStat(int value);
int ReaMobStatRaw(int value); // the formula alone (tests)

// 0.0.0.15 (game.rea_damage_rescale): max(ATK - DEF, ceil(ATK * 100 / (100 + DEF))), at least 1 when ATK > 0.
int ReaDamageRescale(int attack, int defense);
// 0.0.0.15 (game.rea_backstab): true when origin lies in the 120 degree arc behind a monster facing yaw
// (yaw = atan2(dx, dz), the retail convention).
bool ReaIsBehind(const float *monster_pos, float monster_yaw, const float *origin);
inline constexpr float kReaBackstabFactor = 1.2f;
// The monster-taking-damage base (retail: prim->damage - monster->defense).
float ReaMonsterBaseDamage(int attack, int defense, int attacker, const float *monster_pos, float monster_yaw, const float *origin);

// 0.0.0.20 (game.rea_no_oneshot): a hit never takes a player above 1 HP below 1.
float ReaNoOneshot(float damage, int now_hp);
// 0.0.0.14r / 22e (game.rea_guard_all_block): a guarded hit deals nothing (no chip, status or knockback) and
// guard-breaking attacks are guarded too.
bool ReaGuardBlocksAll();
// The player's hit damage after both rules above.
float ReaPlayerHitDamage(float damage, int now_hp, int guarded);
// 0.0.0.20 (game.rea_long_stun): post-hit invincibility multipliers 2 -> 4, 7 -> 15, 3 -> 7.
int ReaStunMultiplier(int retail);

// 0.0.0.20 (game.rea_monster_clip_x3): monster clip 800 -> 2400, SET_CLIP_DIST x20 -> x60, hysteresis +30 -> +400.
float ReaMonsterClip(float retail);
float ReaClipScriptScale(float retail);
float ReaClipHysteresis(float retail);

// 0.0.0.20 (game.rea_spawn_daze): mid-floor spawns start stunned (piyori) for 180 frames unless stun-immune.
inline constexpr int kReaSpawnDazeFrames = 60;  // Rick 6:38 PM: 1/3 of the PS2 0.0.0.20 180 frames, per spawn
inline constexpr int kReaSpawnIdleFrames = 30;  // chest/mimic/nesting-doll spawns: no stun, 0.5 s idle
bool ReaSpawnDaze();

// 0.0.0.27 (game.rea_no_friendly_fire): a monster-owned (owner != 0) monster-kind attack row that names both
// sides loses the monster side, so monsters never hurt (or aggro) each other. DC2 has no charm status.
unsigned ReaFriendlyFireTarget(unsigned target, int kind, int owner);

// 0.0.0.17 (game.rea_r3_zoom): R3 in a dungeon cycles the camera distance 1x -> 2x -> 3x of the retail
// per-map distance instead of the quick Ridepod change. ReaR3Zoom() advances on a press and returns
// true when it consumed it; ReaR3ZoomLevel() is the current multiple (1 when off).
bool ReaR3Zoom();
int  ReaR3ZoomLevel();
int  ReaR3ZoomNext(int level);

// 0.0.0.22 (game.rea_purple_orbs): CPullItem::Draw (ABS orbs) vertex colour 80/80/80 -> C0/40/FF.
struct ReaRgb {
    int r, g, b;
};
ReaRgb ReaPullItemColor();
