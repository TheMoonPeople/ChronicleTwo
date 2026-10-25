#include <gtest/gtest.h>

#include "mainloop.hpp"
#include "platform/config.hpp"
#include "rea_backfloor.hpp"
#include "rea_mod.hpp"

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
