#include <cstring>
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
    EXPECT_EQ(ReaMobClassForRoll(170, true), ReaMobClass::Epic);
    EXPECT_EQ(ReaMobClassForRoll(200, false), ReaMobClass::Spectral);
    EXPECT_EQ(ReaMobClassForRoll(240, true), ReaMobClass::None);
}

TEST(ReaRespawn, EveryClassHasDistinctIcon) {
    const ReaMobClass all[] = {ReaMobClass::Elite, ReaMobClass::Legendary, ReaMobClass::Berserker, ReaMobClass::Cluster,
                               ReaMobClass::NestingDoll, ReaMobClass::Epic, ReaMobClass::Spectral};
    for (const auto a : all) {
        EXPECT_EQ(std::strlen(ReaMobClassIcon(a)), ReaAsciiIcons() ? 1u : 2u);
        for (const auto b : all) {
            if (a != b) {
                EXPECT_STRNE(ReaMobClassIcon(a), ReaMobClassIcon(b));
            }
        }
    }
    EXPECT_STREQ(ReaMobClassIcon(ReaMobClass::None), "");
}

TEST(ReaRespawn, DropRescueFallsBackToGround) {
    EXPECT_FLOAT_EQ(ReaDropGroundY(10.0f, 0.0f), 10.0f);
    EXPECT_FLOAT_EQ(ReaDropGroundY(-400.0f, 0.0f), 0.0f);
    EXPECT_FALSE(ReaDropNeedsRescue(-30.0f, 0.0f, 200));
    EXPECT_TRUE(ReaDropNeedsRescue(-41.0f, 0.0f, 200));
    EXPECT_TRUE(ReaDropNeedsRescue(500.0f, 0.0f, 1));
}

TEST(ReaRespawn, RainbowCyclesHue) {
    EXPECT_EQ(ReaRainbowRgb(0), 0xFF0000u);
    EXPECT_EQ(ReaRainbowRgb(120), 0x00FF00u);
    EXPECT_EQ(ReaRainbowRgb(240), 0x0000FFu);
    EXPECT_EQ(ReaRainbowRgb(360), 0xFF0000u);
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

TEST(ReaPacks, LogoAndBlackWhiteOutfitAreAlwaysOn) {
    ReaModTestScope scope;
    ASSERT_TRUE(ConfigGet().rea_mod);
    const auto names = ReaPackNames();
    const auto [hat, shoe] = ReaHatShoeShuffle();
    const std::size_t overlays = (hat > 0 ? 1u : 0u) + (shoe > 0 ? 1u : 0u);
    ASSERT_EQ(names.size(), (ConfigGet().rea_sewer_nowalls ? 3u : 2u) + overlays);
    EXPECT_EQ(names[0], "logo_colors");
    EXPECT_EQ(names[1], "max_outfit_C");
    std::size_t at = 2;
    if (hat > 0) { EXPECT_EQ(names[at++], "max_hat_" + std::to_string(hat)); }
    if (shoe > 0) { EXPECT_EQ(names[at++], "max_shoe_" + std::to_string(shoe)); }
    if (ConfigGet().rea_sewer_nowalls) { EXPECT_EQ(names[at], "sewer_nowalls"); }
    // The shuffle is fixed for the whole run.
    EXPECT_EQ(ReaHatShoeShuffle(), std::make_pair(hat, shoe));
    EXPECT_GE(hat, 0); EXPECT_LE(hat, 2); EXPECT_GE(shoe, 0); EXPECT_LE(shoe, 2);
}

TEST(ReaRespawn, EffectBaseOutsideMonsterStackIsStale) {
    alignas(16) unsigned char stack[16 * 8] = {};
    EXPECT_TRUE(ReaEffectBaseValid(stack + 16, 5, stack, 4, 10));
    EXPECT_FALSE(ReaEffectBaseValid(stack + 16 * 4, 5, stack, 4, 10));  // past the used part (stack was reset)
    EXPECT_FALSE(ReaEffectBaseValid(stack + 16 * 20, 5, stack, 4, 10)); // other memory (event stack)
    EXPECT_FALSE(ReaEffectBaseValid(stack + 16, -1, stack, 4, 10));     // garbage base_no (the 0.0.0.23 crash)
    EXPECT_FALSE(ReaEffectBaseValid(stack + 16, 10, stack, 4, 10));
    EXPECT_FALSE(ReaEffectBaseValid(nullptr, 5, stack, 4, 10));
}

TEST(ReaRespawn, AsciiIconsAreDistinctPrintableMarks) {
    const bool was = ReaAsciiIconsOverride();
    ReaAsciiIconsOverride() = true;
    const ReaMobClass all[] = {ReaMobClass::Elite, ReaMobClass::Legendary, ReaMobClass::Berserker, ReaMobClass::Cluster,
                               ReaMobClass::NestingDoll, ReaMobClass::Epic, ReaMobClass::Spectral};
    for (auto a : all) {
        const char *icon = ReaMobClassIcon(a);
        ASSERT_EQ(std::strlen(icon), 1u);
        EXPECT_TRUE(icon[0] > 0x20 && icon[0] < 0x7F);
        for (auto b : all) {
            if (a != b) {
                EXPECT_STRNE(icon, ReaMobClassIcon(b));
            }
        }
    }
    ReaAsciiIconsOverride() = was;
}
