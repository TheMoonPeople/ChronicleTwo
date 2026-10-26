#include <gtest/gtest.h>

#include <string>

#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"

TEST(ReaRoguelike, ThrowSpeedStacksFivePercentToEightyFiveCap) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 1: -5% throw delay");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 2: -10% throw delay");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 3: -15% throw delay");
    for (int i = 3; i < 16; i++) {
        ReaRoguelikePick(ReaChoice::ThrowSpeed);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 17: -85% throw delay (MAX)");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "");
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::ThrowSpeed), 17);
    EXPECT_NEAR(ReaRoguelikeThrowDelayScale(), 0.15f, 1e-5f);
}

TEST(ReaRoguelike, AttackRangeStacksToDoubleAtTwenty) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 1.0f, 1e-5f);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)),
              "Attack Range Lv 1: +5% projectile range, falloff 10% further");
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 1.1f, 1e-5f);
    for (int i = 1; i < 19; i++) {
        ReaRoguelikePick(ReaChoice::AttackRange);
    }
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 2.9f, 1e-5f);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)),
              "Attack Range Lv 20: +100% projectile range, no distance falloff (MAX)");
    EXPECT_GE(ReaRoguelikeFalloffScale(), kReaNoFalloffScale);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)), "");
    EXPECT_NEAR(ReaRoguelikeRangeScale(), 2.0f, 1e-5f);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, ThirdChoiceAttackPowerStacksToDoubleAtTwenty) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(static_cast<int>(ReaChoice::Count), 7); // 0.0.0.34: + Stack Size; 0.0.0.35a: + Limit Break, Engineering
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackPower)), "Attack Power Lv 1: +5% damage");
    for (int i = 1; i < 20; i++) {
        ReaRoguelikePick(ReaChoice::AttackPower);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackPower)), "");
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 2.0f, 1e-5f);
    ReaRoguelikeResetForTest();
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 1.0f, 1e-5f);
}

TEST(ReaRoguelike, DecideLaterBanksThePointAndSpendingUsesIt) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_FALSE(ReaRoguelikeSpendBankedForTest(ReaChoice::ThrowSpeed));
    ReaRoguelikeDecideLaterForTest();
    ReaRoguelikeDecideLaterForTest();
    EXPECT_EQ(ReaRoguelikeBanked(), 2);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::AttackPower), 0);
    EXPECT_TRUE(ReaRoguelikeSpendBankedForTest(ReaChoice::AttackPower));
    EXPECT_EQ(ReaRoguelikeBanked(), 1);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::AttackPower), 1);
    ReaRoguelikeResetForTest();
    EXPECT_EQ(ReaRoguelikeBanked(), 0);
}

TEST(ReaRoguelike, StealthCutsAggroFivePercentToHalf) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Stealth)), "Stealth Lv 1: -5% monster aggro range");
    for (int i = 1; i < 9; i++) {
        ReaRoguelikePick(ReaChoice::Stealth);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Stealth)), "Stealth Lv 10: -50% monster aggro range (MAX)");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Stealth)), "");
    EXPECT_NEAR(ReaRoguelikeStealthScale(), 0.5f, 1e-5f);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, SwitchOffMakesEveryPickNeutral) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    ReaRoguelikePick(ReaChoice::AttackPower);
    ReaRoguelikePick(ReaChoice::Stealth);
    ReaRoguelikePick(ReaChoice::AttackRange);
    ReaRoguelikePick(ReaChoice::ThrowSpeed);
    const Config saved = ConfigGet();
    Config off = saved;
    off.rea_roguelike = false;
    ASSERT_TRUE(ConfigChange(off));
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeStealthScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeRangeScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeThrowDelayScale(), 1.0f, 1e-5f);
    ConfigChange(saved);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, AggroRemapKeepsCloseRangeAndStretchesFar) {
    EXPECT_NEAR(ReaAggroRemap(50.0f, 2.5f), 50.0f, 1e-4f);
    EXPECT_NEAR(ReaAggroRemap(100.0f, 2.5f), 100.0f, 1e-4f);
    EXPECT_NEAR(ReaAggroRemap(600.0f, 2.5f), 300.0f, 1e-4f); // a 300 script radius now fires at 600
    EXPECT_NEAR(ReaAggroRemap(600.0f, 1.0f), 600.0f, 1e-4f);
    EXPECT_NEAR(ReaAggroRemap(350.0f, 1.25f), 300.0f, 1e-4f); // 250% x Stealth Lv 10
}

TEST(ReaRoguelike, LimitBreakAndEngineering) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 0), 1);
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 1), 2);
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 50), 100);
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 80), 100);
    EXPECT_EQ(ReaLimitBreakDamageFor(30, 2), 1);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::LimitBreak)), "Limit Break Lv 1: +1% damage while broken");
    EXPECT_EQ(ReaLimitBreakDamage(500), 5);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Engineering)), "Engineering Lv 1: +1% auto-repair chance");
    EXPECT_EQ(ReaRoguelikeMaxLevel(ReaChoice::LimitBreak), 50);
    EXPECT_EQ(ReaRoguelikeMaxLevel(ReaChoice::Engineering), 50);
    EXPECT_TRUE(ReaEngineeringRollFor(1, 0));
    EXPECT_FALSE(ReaEngineeringRollFor(1, 1));
    EXPECT_FALSE(ReaEngineeringRollFor(0, 0));
    EXPECT_FALSE(ReaEngineeringRollFor(99, 50));
    const ReaRoguelikeState saved = ReaRoguelikeExport();
    ReaRoguelikeResetForTest();
    ReaRoguelikeImport(saved);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::LimitBreak), 1);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::Engineering), 1);
    ReaRoguelikeResetForTest();
}