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
// 0.0.0.35a: applies the hit (ReaPlayerHitDamage + AddHp_Point) and logs it to the session log: attack row,
// status/hit flags, raw and final damage, guarded, HP before/after and the attacker's mob class.
class CBattleCharaInfo;
class CColPrim;
float ReaPlayerHitApply(CBattleCharaInfo *battle, const CColPrim *hit, float damage, int guarded);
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

// 0.0.0.27a (game.rea_monster_friendly_fire): monster attacks still hurt other monsters (retail), but a hit from a
// monster-owned primitive (owner != 0) never changes the victim's target. DC2 has no charm status.
bool ReaFriendlyFireKeepsTarget(int owner);

// 0.0.0.17 (game.rea_r3_zoom): R3 in a dungeon cycles the camera distance 1x -> 2x -> 3x of the retail
// per-map distance instead of the quick Ridepod change. ReaR3Zoom() advances on a press and returns
// true when it consumed it; ReaR3ZoomLevel() is the current multiple (1 when off).
bool ReaR3Zoom();
int  ReaR3ZoomLevel();
int  ReaR3ZoomNext(int level);

// 0.0.0.35a (game.rea_jump): the PS2 ISO mod jump (0.0.0.25 caves 0x247300/0x247240/0x1A7F48/0x1BB980).
// ReaJumpLaunch sets vel[1]=6, a backflip replaces x/z with 5 backwards from yaw, then x/z *= 1.4 and
// is remembered; ReaJumpLandKeep() (call once on landing) clears it and is true when |xz|^2 > 1.
bool ReaJump();
void ReaJumpLaunch(float *vel, float yaw, bool backflip);
bool ReaJumpLandKeep();

// 0.0.0.22 (game.rea_purple_orbs): CPullItem::Draw (ABS orbs) vertex colour 80/80/80 -> C0/40/FF.
struct ReaRgb {
    int r, g, b;
};
ReaRgb ReaPullItemColor();

// 0.0.0.35b (game.rea_attack_turn): Dark Cloud 1 style attack steering for Max and Monica. RunScript (ps2/src
// actionchara.cpp, PORT only) opens the window while a damage prim is live and keeps it kReaAttackTurnRecovery
// 60 fps ticks after; a frame where the script runs a move routine, a hit reaction or a non-human closes it.
// Inside it the stick (past kReaAttackTurnDeadzone) turns the yaw toward the camera-relative stick angle, the
// same conversion as HumanMoveIF, by at most kReaAttackTurnDegPerTick per 60 fps tick. No movement.
inline constexpr float kReaAttackTurnDegPerTick = 12.0f;
inline constexpr int   kReaAttackTurnRecovery = 20;
inline constexpr float kReaAttackTurnDeadzone = 0.3f;
bool  ReaAttackTurn();
float ReaAttackTurnStep(float yaw, float target, float max_step);
bool  ReaAttackStickYaw(float stick_x, float stick_y, float camera_angle, float *out_yaw);
bool  ReaAttackTurnWindow(bool swinging, bool reset, int ticks);
float ReaAttackTurnApply(float yaw, float stick_x, float stick_y, float camera_angle, int ticks);
