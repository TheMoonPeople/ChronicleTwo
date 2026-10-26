#include "rea_difficulty.hpp"

#include <algorithm>
#include <cmath>

#include "rea_mod.hpp"

int ReaMobStatRaw(int value) { return std::min((5 * value + 2) >> 2, 0x7fff); }

int ReaMobStat(int value) { return ReaMod(&Config::rea_mob_stats_125) ? ReaMobStatRaw(value) : value; }

int ReaDamageRescale(int attack, int defense) {
    const int subtract = attack - defense;
    const int ratio = defense <= -100 ? attack : (attack * 100 + (100 + defense) - 1) / (100 + defense);
    int base = std::max(subtract, ratio);
    if (attack > 0 && base < 1) {
        base = 1;
    }
    return base;
}

bool ReaIsBehind(const float *monster_pos, float monster_yaw, const float *origin) {
    const float dx = origin[0] - monster_pos[0];
    const float dz = origin[2] - monster_pos[2];
    if (dx == 0.0f && dz == 0.0f) {
        return false;
    }
    constexpr float kPi = 3.14159265358979f;
    float rel = std::atan2(dx, dz) - monster_yaw;
    rel = std::remainder(rel, 2.0f * kPi);
    return std::fabs(rel) >= kPi - kPi / 3.0f; // within 60 degrees of straight behind: a 120 degree rear arc
}

float ReaMonsterBaseDamage(int attack, int defense, int attacker, const float *monster_pos, float monster_yaw, const float *origin) {
    float damage = ReaMod(&Config::rea_damage_rescale) ? static_cast<float>(ReaDamageRescale(attack, defense))
                                                       : static_cast<float>(attack - defense);
    if (ReaMod(&Config::rea_backstab) && (attacker == 0 || attacker == 1) && damage > 0.0f &&
        ReaIsBehind(monster_pos, monster_yaw, origin)) {
        damage *= kReaBackstabFactor;
    }
    if ((attacker == 0 || attacker == 1) && damage > 0.0f) {
        damage *= ReaRoguelikeDamageScale();
    }
    return damage;
}

float ReaNoOneshot(float damage, int now_hp) {
    if (now_hp > 1 && static_cast<float>(now_hp) - damage < 1.0f) {
        return static_cast<float>(now_hp - 1);
    }
    return damage;
}

bool ReaGuardBlocksAll() { return ReaMod(&Config::rea_guard_all_block); }

float ReaPlayerHitDamage(float damage, int now_hp, int guarded) {
    // 0.0.0.35a (Rick, Oct 24: guarding = no damage at all): a guarded hit always deals 0, mods on or off.
    if (guarded != 0) {
        return 0.0f;
    }
    return ReaMod(&Config::rea_no_oneshot) ? ReaNoOneshot(damage, now_hp) : damage;
}

int ReaStunMultiplier(int retail) {
    if (!ReaMod(&Config::rea_long_stun)) {
        return retail;
    }
    switch (retail) {
    case 2: return 4;
    case 7: return 15;
    case 3: return 7;
    default: return retail;
    }
}

float ReaMonsterClip(float retail) { return ReaMod(&Config::rea_monster_clip_x3) && retail == 800.0f ? 2400.0f : retail; }
float ReaClipScriptScale(float retail) { return ReaMod(&Config::rea_monster_clip_x3) && retail == 20.0f ? 60.0f : retail; }
float ReaClipHysteresis(float retail) { return ReaMod(&Config::rea_monster_clip_x3) && retail == 30.0f ? 400.0f : retail; }

bool ReaSpawnDaze() { return ReaMod(&Config::rea_spawn_daze); }

bool ReaFriendlyFireKeepsTarget(int owner) { return owner != 0 && ReaMod(&Config::rea_monster_friendly_fire); }

namespace {
int g_rea_r3_level = 1;
}

int ReaR3ZoomNext(int level) { return level >= 3 || level < 1 ? 1 : level + 1; }

bool ReaR3Zoom() {
    if (!ReaMod(&Config::rea_r3_zoom)) {
        g_rea_r3_level = 1;
        return false;
    }
    g_rea_r3_level = ReaR3ZoomNext(g_rea_r3_level);
    return true;
}

namespace {
bool  g_rea_jump_boost = false;
float g_rea_jump_vx = 0.0f;
float g_rea_jump_vz = 0.0f;
} // namespace

bool ReaJump() { return ReaMod(&Config::rea_jump); }

void ReaJumpLaunch(float *vel, float yaw, bool backflip) {
    vel[1] = 6.0f;
    if (backflip) {
        vel[0] = -5.0f * std::sin(yaw);
        vel[2] = -5.0f * std::cos(yaw);
    }
    vel[0] *= 1.4f;
    vel[2] *= 1.4f;
    g_rea_jump_vx = vel[0];
    g_rea_jump_vz = vel[2];
    g_rea_jump_boost = true;
}

bool ReaJumpLandKeep() {
    const bool keep = g_rea_jump_boost && g_rea_jump_vx * g_rea_jump_vx + g_rea_jump_vz * g_rea_jump_vz > 1.0f;
    g_rea_jump_boost = false;
    return keep;
}

int ReaR3ZoomLevel() { return ReaMod(&Config::rea_r3_zoom) ? g_rea_r3_level : 1; }

ReaRgb ReaPullItemColor() {
    return ReaMod(&Config::rea_purple_orbs) ? ReaRgb{0xC0, 0x40, 0xFF} : ReaRgb{0x80, 0x80, 0x80};
}

namespace {
int g_rea_attack_turn_left = 0;
constexpr float kReaTurnPi = 3.14159265358979f;
} // namespace

bool ReaAttackTurn() { return ReaMod(&Config::rea_attack_turn); }

float ReaAttackTurnStep(float yaw, float target, float max_step) {
    float diff = std::remainder(target - yaw, 2.0f * kReaTurnPi);
    diff = std::clamp(diff, -max_step, max_step);
    return std::remainder(yaw + diff, 2.0f * kReaTurnPi);
}

bool ReaAttackStickYaw(float stick_x, float stick_y, float camera_angle, float *out_yaw) {
    if (stick_x * stick_x + stick_y * stick_y < kReaAttackTurnDeadzone * kReaAttackTurnDeadzone) {
        return false;
    }
    const float move_x = stick_x * std::cos(camera_angle) + stick_y * std::sin(camera_angle);
    const float move_z = -stick_x * std::sin(camera_angle) + stick_y * std::cos(camera_angle);
    *out_yaw = std::atan2(move_x, move_z);
    return true;
}

bool ReaAttackTurnWindow(bool swinging, bool reset, int ticks) {
    if (reset) {
        g_rea_attack_turn_left = 0;
        return false;
    }
    if (swinging) {
        g_rea_attack_turn_left = kReaAttackTurnRecovery;
        return true;
    }
    if (g_rea_attack_turn_left > 0) {
        g_rea_attack_turn_left -= std::max(ticks, 1);
        return true;
    }
    return false;
}

float ReaAttackTurnApply(float yaw, float stick_x, float stick_y, float camera_angle, int ticks) {
    float target = 0.0f;
    if (!ReaAttackStickYaw(stick_x, stick_y, camera_angle, &target)) {
        return yaw;
    }
    const float step = kReaAttackTurnDegPerTick * (kReaTurnPi / 180.0f) * static_cast<float>(std::max(ticks, 1));
    return ReaAttackTurnStep(yaw, target, step);
}
