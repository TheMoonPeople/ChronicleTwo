#include <gtest/gtest.h>

#include <cmath>

#include "rea_difficulty.hpp"
#include "rea_mod.hpp"

// PS2 ISO mod values the PC port must match exactly (see PORT_PLAN_REA.md, 0.0.0.23b parity table).
TEST(ReaDifficulty, MobStatsArePlus25PercentRounded) {
    EXPECT_EQ(ReaMobStatRaw(100), 125);
    EXPECT_EQ(ReaMobStatRaw(1), 1);
    EXPECT_EQ(ReaMobStatRaw(2), 3);
    EXPECT_EQ(ReaMobStatRaw(0x7fff), 0x7fff);
}

TEST(ReaDifficulty, DamageRescale) {
    EXPECT_EQ(ReaDamageRescale(100, 0), 100);
    EXPECT_EQ(ReaDamageRescale(100, 100), 50);
    EXPECT_EQ(ReaDamageRescale(10, 50), 7);
    EXPECT_EQ(ReaDamageRescale(1, 500), 1);
    EXPECT_EQ(ReaDamageRescale(0, 10), 0);
}

TEST(ReaDifficulty, BackstabArcIs120Degrees) {
    const float monster[3] = {0, 0, 0};
    const float behind[3] = {0, 0, -10};
    const float front[3] = {0, 0, 10};
    const float side[3] = {10, 0, 0};
    EXPECT_TRUE(ReaIsBehind(monster, 0, behind));
    EXPECT_FALSE(ReaIsBehind(monster, 0, front));
    EXPECT_FALSE(ReaIsBehind(monster, 0, side));
}

TEST(ReaDifficulty, NoOneshotLeavesOneHp) {
    EXPECT_FLOAT_EQ(ReaNoOneshot(500, 100), 99);
    EXPECT_FLOAT_EQ(ReaNoOneshot(10, 100), 10);
    EXPECT_FLOAT_EQ(ReaNoOneshot(10, 1), 10);
}

TEST(ReaDifficulty, GatedValuesMatchPs2) {
    ReaModTestScope scope;
    EXPECT_EQ(ReaStunMultiplier(2), 4);
    EXPECT_EQ(ReaStunMultiplier(7), 15);
    EXPECT_EQ(ReaStunMultiplier(3), 7);
    EXPECT_FLOAT_EQ(ReaMonsterClip(800), 2400);
    EXPECT_FLOAT_EQ(ReaClipScriptScale(20), 60);
    EXPECT_FLOAT_EQ(ReaClipHysteresis(30), 400);
    EXPECT_EQ(ReaMobStat(100), 125);
    EXPECT_TRUE(ReaSpawnDaze());
    EXPECT_EQ(kReaSpawnDazeFrames, 60);
    EXPECT_EQ(kReaSpawnIdleFrames, 30);
    const ReaRgb orb = ReaPullItemColor();
    EXPECT_EQ(orb.r, 0xC0);
    EXPECT_EQ(orb.g, 0x40);
    EXPECT_EQ(orb.b, 0xFF);
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(50, 100, 1), 0);
}

TEST(ReaDifficulty, R3ZoomCycles) {
    EXPECT_EQ(ReaR3ZoomNext(1), 2);
    EXPECT_EQ(ReaR3ZoomNext(2), 3);
    EXPECT_EQ(ReaR3ZoomNext(3), 1);
    ReaModTestScope scope;
    const int start = ReaR3ZoomLevel();
    EXPECT_TRUE(ReaR3Zoom());
    EXPECT_EQ(ReaR3ZoomLevel(), ReaR3ZoomNext(start));
    while (ReaR3ZoomLevel() != 1) {
        ReaR3Zoom();
    }
}

TEST(ReaDifficulty, JumpMatchesPs2Mod) {
    float v[4] = {2.0f, -1.0f, 1.0f, 1.0f};
    ReaJumpLaunch(v, 0.0f, false);
    EXPECT_FLOAT_EQ(v[1], 6.0f);
    EXPECT_FLOAT_EQ(v[0], 2.8f);
    EXPECT_FLOAT_EQ(v[2], 1.4f);
    EXPECT_TRUE(ReaJumpLandKeep());
    EXPECT_FALSE(ReaJumpLandKeep());
    float b[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    ReaJumpLaunch(b, 0.0f, true);
    EXPECT_NEAR(b[0], 0.0f, 1e-5f);
    EXPECT_FLOAT_EQ(b[2], -7.0f);
    EXPECT_TRUE(ReaJumpLandKeep());
    float s[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    ReaJumpLaunch(s, 1.0f, false);
    EXPECT_FALSE(ReaJumpLandKeep());
}

TEST(ReaDifficulty, RetailWhenForced) {
    EXPECT_EQ(ReaMobStat(100), 100);
    EXPECT_EQ(ReaStunMultiplier(2), 2);
    EXPECT_FLOAT_EQ(ReaMonsterClip(800), 800);
    EXPECT_EQ(ReaPullItemColor().r, 0x80);
    EXPECT_FALSE(ReaR3Zoom());
    EXPECT_EQ(ReaR3ZoomLevel(), 1);
}

// 0.0.0.35a: guarding means no damage at all, with the REA mods on or off; unguarded hits keep the no-one-shot rule.
TEST(ReaDifficulty, GuardedHitsNeverReduceHp) {
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(50, 100, 1), 0);
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(500, 100, 1), 0);
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(200, 100, 0), 200);  // retail: an unguarded lethal hit is not clamped
    ReaModTestScope scope;
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(50, 100, 1), 0);
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(1, 2, 1), 0);
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(200, 100, 0), 99);   // no_oneshot leaves 1 HP
    EXPECT_FLOAT_EQ(ReaPlayerHitDamage(10, 100, 0), 10);
}

// 0.0.0.35b (game.rea_attack_turn): capped turn toward the camera-relative stick angle, window bookkeeping.
TEST(ReaDifficulty, AttackTurnStepIsCappedAndWraps) {
    constexpr float kDeg = 3.14159265358979f / 180.0f;
    EXPECT_NEAR(ReaAttackTurnStep(0.0f, 90.0f * kDeg, 12.0f * kDeg), 12.0f * kDeg, 1e-5f);
    EXPECT_NEAR(ReaAttackTurnStep(0.0f, -90.0f * kDeg, 12.0f * kDeg), -12.0f * kDeg, 1e-5f);
    EXPECT_NEAR(ReaAttackTurnStep(0.0f, 5.0f * kDeg, 12.0f * kDeg), 5.0f * kDeg, 1e-5f);
    // 170 -> -170 goes the short way through 180.
    const float wrapped = ReaAttackTurnStep(170.0f * kDeg, -170.0f * kDeg, 12.0f * kDeg);
    EXPECT_NEAR(std::fabs(wrapped), 178.0f * kDeg, 1e-4f);
}

TEST(ReaDifficulty, AttackTurnStickUsesCameraAndDeadzone) {
    float yaw = 123.0f;
    EXPECT_FALSE(ReaAttackStickYaw(0.1f, 0.1f, 0.0f, &yaw));
    EXPECT_EQ(yaw, 123.0f);
    ASSERT_TRUE(ReaAttackStickYaw(0.0f, 1.0f, 0.0f, &yaw));
    EXPECT_NEAR(yaw, 0.0f, 1e-5f);
    ASSERT_TRUE(ReaAttackStickYaw(1.0f, 0.0f, 0.0f, &yaw));
    EXPECT_NEAR(yaw, 3.14159265f / 2.0f, 1e-5f);
    // Same as HumanMoveIF: the stick direction rotates with the camera angle.
    ASSERT_TRUE(ReaAttackStickYaw(0.0f, 1.0f, 3.14159265f / 2.0f, &yaw));
    EXPECT_NEAR(yaw, 3.14159265f / 2.0f, 1e-5f);
    // Inside the deadzone the yaw is untouched; outside, one 30 fps frame (2 ticks) turns at most 24 degrees.
    EXPECT_EQ(ReaAttackTurnApply(0.5f, 0.0f, 0.0f, 0.0f, 2), 0.5f);
    EXPECT_NEAR(ReaAttackTurnApply(0.0f, 1.0f, 0.0f, 0.0f, 2), 24.0f * 3.14159265f / 180.0f, 1e-5f);
}

TEST(ReaDifficulty, AttackTurnWindowCoversSwingAndRecovery) {
    ReaAttackTurnWindow(false, true, 2);
    EXPECT_FALSE(ReaAttackTurnWindow(false, false, 2));
    EXPECT_TRUE(ReaAttackTurnWindow(true, false, 2));
    int open = 0;
    while (ReaAttackTurnWindow(false, false, 2)) {
        ++open;
        ASSERT_LT(open, 100);
    }
    EXPECT_EQ(open, kReaAttackTurnRecovery / 2);
    EXPECT_TRUE(ReaAttackTurnWindow(true, false, 2));
    EXPECT_FALSE(ReaAttackTurnWindow(false, true, 2)); // a move routine or hit reaction closes it at once
    EXPECT_FALSE(ReaAttackTurnWindow(false, false, 2));
}
