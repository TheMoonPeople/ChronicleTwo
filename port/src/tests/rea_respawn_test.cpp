#include <gtest/gtest.h>

#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_packs.hpp"
#include "rea_respawn.hpp"

TEST(ReaRespawn, WaveWaitsForGraceAndInterval) {
    EXPECT_EQ(ReaRespawnWaveSize(kReaRespawnGraceTicks - 1, kReaRespawnIntervalTicks, 0, 40, 0, 3), 0);
    EXPECT_EQ(ReaRespawnWaveSize(kReaRespawnGraceTicks, kReaRespawnIntervalTicks - 1, 0, 40, 0, 3), 0);
    EXPECT_EQ(ReaRespawnWaveSize(kReaRespawnIntervalTicks, kReaRespawnIntervalTicks, 0, 40, 0, 3), 3);
}

TEST(ReaRespawn, WaveRespectsCaps) {
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 39, 40, 0, 4), 1);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 40, 40, 0, 4), 0);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, kReaRespawnFloorTotal - 2, 4), 2);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, kReaRespawnFloorTotal, 4), 0);
}

TEST(ReaRespawn, MobClassRolls) {
    EXPECT_EQ(ReaMobClassForRoll(0, true), ReaMobClass::Legendary);
    EXPECT_EQ(ReaMobClassForRoll(10, true), ReaMobClass::Elite);
    EXPECT_EQ(ReaMobClassForRoll(60, true), ReaMobClass::Berserker);
    EXPECT_EQ(ReaMobClassForRoll(100, true), ReaMobClass::NestingDoll);
    EXPECT_EQ(ReaMobClassForRoll(130, true), ReaMobClass::Cluster);
    EXPECT_EQ(ReaMobClassForRoll(130, false), ReaMobClass::None);
    EXPECT_EQ(ReaMobClassForRoll(999, true), ReaMobClass::None);
    EXPECT_STREQ(ReaMobClassName(ReaMobClass::NestingDoll), "Nesting doll");
}

TEST(ReaRespawn, MobClassScaling) {
    EXPECT_EQ(ReaMobClassLifePercent(ReaMobClass::Elite), 200);
    EXPECT_EQ(ReaMobClassLifePercent(ReaMobClass::Legendary), 500);
    EXPECT_EQ(ReaMobClassAttackPercent(ReaMobClass::Legendary), 300);
    EXPECT_EQ(ReaMobClassAttackPercent(ReaMobClass::Berserker), 100);
    EXPECT_EQ(ReaNestingChancePercent(0), 100);
    EXPECT_EQ(ReaNestingChancePercent(1), 50);
    EXPECT_EQ(ReaNestingChancePercent(7), 0);
}

TEST(ReaRespawn, MarkerColourIsBlue) {
    EXPECT_EQ(kReaRespawnMarkerR, 0x20);
    EXPECT_EQ(kReaRespawnMarkerG, 0x60);
    EXPECT_EQ(kReaRespawnMarkerB, 0xFF);
}

TEST(ReaPacks, RetailHasNoPacks) {
    // The test binary forces retail behaviour outside ReaModTestScope.
    EXPECT_TRUE(ReaPackNames().empty());
}

TEST(ReaPacks, DefaultsPickLogoAndOutfitA) {
    ReaModTestScope scope;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_logo_colors);
    ASSERT_EQ(ConfigGet().rea_max_outfit, 1);
    const auto names = ReaPackNames();
    ASSERT_EQ(names.size(), 2u);
    EXPECT_EQ(names[0], "logo_colors");
    EXPECT_EQ(names[1], "max_outfit_A");
}
