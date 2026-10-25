#include <gtest/gtest.h>

#include "mainloop.hpp"
#include "platform/config.hpp"
#include "rea_backfloor.hpp"
#include "rea_mod.hpp"
#include "save_json.hpp"

TEST(ReaBackFloor, FallNeedsDistanceAndFrames) {
    ReaFallTracker t;
    EXPECT_FALSE(ReaBackFloorFallStep(t, 0.0f));
    float y = 0.0f;
    bool  fired = false;
    int   frames = 0;
    while (!fired && frames < 200) {
        y -= 12.0f;
        ++frames;
        fired = ReaBackFloorFallStep(t, y);
    }
    EXPECT_TRUE(fired);
    EXPECT_EQ(frames, kReaBackFloorFallFrames);
}

TEST(ReaBackFloor, WalkingSlopeJumpAndTeleportDoNotFire) {
    ReaFallTracker t;
    float          y = 0.0f;
    ReaBackFloorFallStep(t, y);
    for (int i = 0; i < 500; ++i) {
        y -= 1.0f; // slope
        EXPECT_FALSE(ReaBackFloorFallStep(t, y));
    }
    for (int i = 0; i < 10; ++i) {
        EXPECT_FALSE(ReaBackFloorFallStep(t, y + 5.0f * i)); // jump up
    }
    EXPECT_FALSE(ReaBackFloorFallStep(t, y - 1000.0f)); // one-frame warp
    EXPECT_FALSE(ReaBackFloorFallStep(t, y - 1000.0f));
}

TEST(ReaBackFloor, ShortDropDoesNotFire) {
    ReaFallTracker t;
    ReaBackFloorFallStep(t, 0.0f);
    float y = 0.0f;
    for (int i = 0; i < 30; ++i) {
        y -= 2.0f; // 60 units total
        EXPECT_FALSE(ReaBackFloorFallStep(t, y));
    }
}

TEST(ReaBackFloor, StatAndLootScaling) {
    EXPECT_EQ(ReaBackFloorStatPercent(0), 100);
    EXPECT_EQ(ReaBackFloorStatPercent(3), 130);
    EXPECT_EQ(ReaBackFloorStatPercent(-2), 100);
    EXPECT_EQ(ReaBackFloorLootFloor(2, 0, 9), 2);
    EXPECT_EQ(ReaBackFloorLootFloor(2, 3, 9), 5);
    EXPECT_EQ(ReaBackFloorLootFloor(7, 5, 9), 9);
    EXPECT_EQ(ReaBackFloorLootFloor(9, 5, 9), 9);
}

TEST(ReaBackFloor, ChainCountsAndExitReturnsToOrigin) {
    ReaModTestScope scope;
    ReaBackFloorReset();
    ReaBackFloorTestBegin(kReaBackFloorStage, 3);
    INIT_LOOP_ARG arg;
    arg.map_no = kReaBackFloorStage;
    arg.floor_no = 3;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    EXPECT_EQ(ReaBackFloorDepth(), ConfigGet().rea_mod && ConfigGet().rea_backfloors ? 1 : 0);
    ReaBackFloorTestBegin(kReaBackFloorStage, 3);
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    // The floor's exit asks for floor 4; it goes back to floor 3 and ends the chain.
    INIT_LOOP_ARG exit_arg;
    exit_arg.map_no = kReaBackFloorStage;
    exit_arg.floor_no = 4;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, exit_arg);
    if (ConfigGet().rea_mod && ConfigGet().rea_backfloors) {
        EXPECT_EQ(exit_arg.floor_no, 3);
    }
    EXPECT_EQ(ReaBackFloorDepth(), 0);
}

TEST(ReaBackFloor, LeavingTheDungeonEndsTheChain) {
    ReaModTestScope scope;
    ReaBackFloorReset();
    ReaBackFloorTestBegin(kReaBackFloorStage, 1);
    INIT_LOOP_ARG arg;
    arg.map_no = kReaBackFloorStage;
    arg.floor_no = 1;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    INIT_LOOP_ARG town;
    ReaBackFloorBeforeLoopInit(LOOP_EDIT, town);
    EXPECT_EQ(ReaBackFloorDepth(), 0);
}

TEST(ReaBackFloor, RetailIsOff) {
    ReaBackFloorReset();
    ReaBackFloorTestBegin(kReaBackFloorStage, 1);
    INIT_LOOP_ARG arg;
    arg.map_no = kReaBackFloorStage;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    EXPECT_EQ(ReaBackFloorDepth(), 0); // g_rea_force_retail in the test binary
    ReaBackFloorReset();
}

TEST(ReaBackFloor, HudText) {
    EXPECT_EQ(ReaBackFloorHudText(0), "");
    EXPECT_EQ(ReaBackFloorHudText(1), "Back Floor 1");
    EXPECT_EQ(ReaBackFloorHudText(250), "Back Floor 99");
}

TEST(ReaBackFloor, JesterEverySecondFloorOnOrdinaryChests) {
    EXPECT_FALSE(ReaBackFloorWantsJester(1, false, 0x40, 10));
    EXPECT_TRUE(ReaBackFloorWantsJester(2, false, 0x40, 10));
    EXPECT_TRUE(ReaBackFloorWantsJester(4, false, 0x200, 10));
    EXPECT_FALSE(ReaBackFloorWantsJester(2, true, 0x40, 10));   // one a floor
    EXPECT_FALSE(ReaBackFloorWantsJester(2, false, 0x41, 10));  // crystal / map box
    EXPECT_FALSE(ReaBackFloorWantsJester(2, false, 0x101, 10)); // mimic
    EXPECT_FALSE(ReaBackFloorWantsJester(2, false, 0x80, 10));  // already two items
    EXPECT_FALSE(ReaBackFloorWantsJester(2, false, 0x40, -1));  // empty
    EXPECT_FALSE(ReaBackFloorWantsJester(0, false, 0x40, 10));
    EXPECT_EQ(ReaBackFloorJesterFlags(0x40), 0x80);
    EXPECT_EQ(ReaBackFloorJesterFlags(0x202), 0x82);
}

TEST(ReaBackFloor, AdjustChestMakesOneJester) {
    ReaModTestScope scope;
    if (!(ConfigGet().rea_mod && ConfigGet().rea_backfloors)) {
        GTEST_SKIP();
    }
    ReaBackFloorReset();
    INIT_LOOP_ARG arg;
    arg.map_no = 3;
    arg.floor_no = 2;
    for (int i = 0; i < 2; ++i) {
        ReaBackFloorTestBegin(3, 2);
        ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    }
    ASSERT_EQ(ReaBackFloorDepth(), 2);
    int flags = 0x40, item1 = -1, num1 = 0;
    ReaBackFloorAdjustChest(flags, 0x41, 1, item1, num1); // first ordinary chest on an even back floor
    EXPECT_EQ(flags, 0x80);
    EXPECT_EQ(item1, 0x41);
    int flags2 = 0x40, item2 = -1, num2 = 0;
    ReaBackFloorAdjustChest(flags2, 7, 1, item2, num2);
    EXPECT_EQ(flags2, 0x40);
    EXPECT_EQ(item2, -1);
    ReaBackFloorReset();
}

TEST(ReaBackFloor, OtherDungeonsChain) {
    ReaModTestScope scope;
    ReaBackFloorReset();
    ReaBackFloorTestBegin(5, 7);
    INIT_LOOP_ARG arg;
    arg.map_no = 5;
    arg.floor_no = 7;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    EXPECT_EQ(ReaBackFloorDepth(), ConfigGet().rea_mod && ConfigGet().rea_backfloors ? 1 : 0);
    EXPECT_EQ(ReaBackFloorStage(), 5);
    EXPECT_EQ(ReaBackFloorOrigin(), 7);
    ReaBackFloorReset();
}

TEST(ReaBackFloor, RestoreSurvivesTitleModesAndChecksTheMap) {
    ReaModTestScope scope;
    const bool on = ConfigGet().rea_mod && ConfigGet().rea_backfloors;
    ReaBackFloorRestore(3, 4, 2);
    INIT_LOOP_ARG title;
    ReaBackFloorBeforeLoopInit(LOOP_TITLE, title);
    INIT_LOOP_ARG arg;
    arg.map_no = 2;
    arg.floor_no = 4;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    EXPECT_EQ(ReaBackFloorDepth(), on ? 3 : 0);
    EXPECT_EQ(ReaBackFloorOrigin(), 4);
    // Wrong map: dropped.
    ReaBackFloorRestore(3, 4, 2);
    arg.map_no = 1;
    ReaBackFloorBeforeLoopInit(LOOP_DUNGEON, arg);
    EXPECT_EQ(ReaBackFloorDepth(), 0);
    // Depth 0 clears.
    ReaBackFloorRestore(0, 4, 2);
    EXPECT_EQ(ReaBackFloorStage(), -1);
    ReaBackFloorReset();
}

TEST(ReaBackFloor, DeathLosesHalfOfEachGainedStackAndGilda) {
    const ReaItemCounts start = {{10, 2}, {20, 1}};
    const ReaItemCounts now = {{10, 7}, {20, 1}, {30, 3}, {40, 1}};
    const ReaItemCounts loss = ReaBackFloorDeathLoss(start, now);
    ASSERT_EQ(loss.size(), 2u); // item 10 gained 5 -> lose 2, item 30 gained 3 -> lose 1, item 40 gained 1 -> 0
    EXPECT_EQ(loss[0], (std::pair<int, int>{10, 2}));
    EXPECT_EQ(loss[1], (std::pair<int, int>{30, 1}));
    EXPECT_EQ(ReaBackFloorMoneyLoss(1000, 1501), 250);
    EXPECT_EQ(ReaBackFloorMoneyLoss(1000, 900), 0);
}

TEST(ReaBackFloor, EveryFiveBackFloorsOpensTheNextMainFloorButNotTheBoss) {
    EXPECT_FALSE(ReaBackFloorUnlockDue(0));
    EXPECT_FALSE(ReaBackFloorUnlockDue(4));
    EXPECT_TRUE(ReaBackFloorUnlockDue(5));
    EXPECT_TRUE(ReaBackFloorUnlockDue(10));
    EXPECT_EQ(ReaBackFloorUnlockTarget({1, 1, 0, 0}), 2);
    EXPECT_EQ(ReaBackFloorUnlockTarget({1, 1, 1, 0}), -1); // last record is the boss floor
    EXPECT_EQ(ReaBackFloorUnlockTarget({}), -1);
}

TEST(ReaBackFloor, MonstersComeFromDeeperFloorsButNotTheBoss) {
    EXPECT_EQ(ReaBackFloorMonsterFloor(3, 0, 7), 3);
    EXPECT_EQ(ReaBackFloorMonsterFloor(3, 2, 7), 5);
    EXPECT_EQ(ReaBackFloorMonsterFloor(3, 9, 7), 7);
    EXPECT_EQ(ReaBackFloorMonsterFloor(8, 2, 7), 8);
}

TEST(ReaBackFloor, ClearCountsArePerDungeonAndAcrossChains) {
    ReaBackFloorImportProgress(nullptr);
    ReaBackFloorTestReached(2);
    ReaBackFloorTestReached(2);
    ReaBackFloorTestReached(4);
    ReaBackFloorReset(); // a new chain keeps the counts
    ReaBackFloorTestReached(2);
    EXPECT_EQ(ReaBackFloorClears(2), 3);
    EXPECT_EQ(ReaBackFloorClears(4), 1);
    EXPECT_EQ(ReaBackFloorClears(0), 0);
    EXPECT_TRUE(ReaBackFloorHasSaveState(false));
    ReaBackFloorImportProgress(nullptr);
    EXPECT_FALSE(ReaBackFloorHasSaveState(false));
}

TEST(ReaBackFloor, RareChanceGrowsWithDepthToHalf) {
    EXPECT_EQ(ReaBackFloorRareChance(0), 0);
    EXPECT_EQ(ReaBackFloorRareChance(1), 5);
    EXPECT_EQ(ReaBackFloorRareChance(6), 30);
    EXPECT_EQ(ReaBackFloorRareChance(10), 50);
    EXPECT_EQ(ReaBackFloorRareChance(40), 50);
}

TEST(ReaBackFloor, MimicBossFromDepthTenWithTheDungeonsMimics) {
    EXPECT_FALSE(ReaBackFloorMimicBossDue(9));
    EXPECT_TRUE(ReaBackFloorMimicBossDue(10));
    EXPECT_EQ(ReaBackFloorMimicIds(0), (std::pair<int, int>{245, 246}));
    EXPECT_EQ(ReaBackFloorMimicIds(6), (std::pair<int, int>{263, 264}));
    EXPECT_EQ(ReaBackFloorMimicIds(99), (std::pair<int, int>{263, 264}));
}

TEST(ReaBackFloor, StaminaDrainsToZeroAndThePlateShowsIt) {
    float stamina = kReaStaminaMax;
    for (int i = 0; i < static_cast<int>(kReaStaminaFrames) + 10; ++i) {
        stamina = ReaBackFloorStaminaStep(stamina);
    }
    EXPECT_FLOAT_EQ(stamina, 0.0f);
    EXPECT_EQ(ReaBackFloorStatusText(3, 42.2f, false), "Back Floor 3   Stamina 43");
    EXPECT_EQ(ReaBackFloorStatusText(0, 100.0f, true), "Back Floor Key");
    EXPECT_EQ(ReaBackFloorStatusText(0, 100.0f, false), "");
}

TEST(ReaBackFloor, KeyIsUsedUpAndOpenedFloorsAreFree) {
    ReaBackFloorImportProgress(nullptr);
    ReaBackFloorReset();
    ReaBackFloorTestGiveKey(true);
    ReaBackFloorTestUseEntry(1, 2);
    EXPECT_FALSE(ReaBackFloorHasKey());
    EXPECT_TRUE(ReaBackFloorOpened(1, 2));
    EXPECT_FALSE(ReaBackFloorOpened(1, 3));
    ReaBackFloorTestGiveKey(true);
    ReaBackFloorTestUseEntry(1, 2); // free: the key is kept
    EXPECT_TRUE(ReaBackFloorHasKey());
    EXPECT_TRUE(ReaBackFloorHasSaveState(false));
    ReaBackFloorSave save;
    ReaBackFloorExport(save, false);
    EXPECT_EQ(save.opened, (std::vector<std::pair<int, int>>{{1, 2}}));
    ReaBackFloorImportProgress(nullptr);
    EXPECT_FALSE(ReaBackFloorOpened(1, 2));
    ReaBackFloorImportProgress(&save);
    EXPECT_TRUE(ReaBackFloorOpened(1, 2));
    ReaBackFloorImportProgress(nullptr);
    ReaBackFloorTestGiveKey(false);
}
