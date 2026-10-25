#include <gtest/gtest.h>

#include <string>

#include "rea_roguelike.hpp"

TEST(ReaRoguelike, ThrowSpeedStacksFivePercentToEightyFiveCap) {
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
    ReaRoguelikeResetForTest();
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)), "Attack Range Lv 1: +5% projectile range");
    for (int i = 1; i < 19; i++) {
        ReaRoguelikePick(ReaChoice::AttackRange);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)), "Attack Range Lv 20: +100% projectile range (MAX)");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)), "");
    EXPECT_NEAR(ReaRoguelikeRangeScale(), 2.0f, 1e-5f);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, ThirdChoiceAttackPowerStacksToDoubleAtTwenty) {
    ReaRoguelikeResetForTest();
    EXPECT_EQ(static_cast<int>(ReaChoice::Count), 3);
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
