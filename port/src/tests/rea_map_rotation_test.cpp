#include <gtest/gtest.h>

#include "rea_map_rotation.hpp"
#include "rea_mod.hpp"

TEST(ReaMapRotation, SevenStepsLoop) {
    ReaModTestScope scope;
    ReaMapStepSet(0);
    const float scale[] = {1, 1, 1, 1.0f / 3, 1.0f / 3, 1.0f / 3, 1};
    const int alpha[] = {0x80, 0x40, 0x20, 0x80, 0x40, 0x20, 0};
    for (int i = 0; i < kReaMapSteps; i++) {
        EXPECT_EQ(ReaMapStep(), i);
        EXPECT_FLOAT_EQ(ReaMapScale(), scale[i]) << i;
        EXPECT_EQ(ReaMapAlpha(0x80, false), alpha[i]) << i;
        EXPECT_EQ(ReaMapHidden(), i == 6);
        ReaMapStepNext();
    }
    EXPECT_EQ(ReaMapStep(), 0);
    ReaMapStepSet(6);
    EXPECT_EQ(ReaMapAlpha(0x80, true), 0x80); // Select's large map stays visible while hidden
    ReaMapStepSet(0);
}

TEST(ReaMapRotation, HoldModeTapCyclesHoldChanges) {
    ReaModTestScope scope;
    ReaMapStepSet(0);
    ReaL3Reset();
    EXPECT_FALSE(ReaL3FrameMode(REA_L3_SNAP_HOLD, true, false));
    EXPECT_FALSE(ReaL3FrameMode(REA_L3_SNAP_HOLD, false, false));
    EXPECT_EQ(ReaMapStep(), 1);
    int fired = 0;
    for (int i = 0; i < kReaL3HoldFrames + 10; i++) {
        fired += ReaL3FrameMode(REA_L3_SNAP_HOLD, true, false);
    }
    EXPECT_EQ(fired, 1);
    ReaL3FrameMode(REA_L3_SNAP_HOLD, false, false);
    EXPECT_EQ(ReaMapStep(), 1);
    ReaMapStepSet(0);
}

TEST(ReaMapRotation, SameAndL1Modes) {
    ReaModTestScope scope;
    ReaMapStepSet(0);
    ReaL3Reset();
    EXPECT_TRUE(ReaL3FrameMode(REA_L3_SNAP_SAME, true, false));
    EXPECT_FALSE(ReaL3FrameMode(REA_L3_SNAP_SAME, true, false));
    ReaL3FrameMode(REA_L3_SNAP_SAME, false, false);
    EXPECT_EQ(ReaMapStep(), 1);
    EXPECT_TRUE(ReaL3FrameMode(REA_L3_SNAP_L1, true, true));
    ReaL3FrameMode(REA_L3_SNAP_L1, false, false);
    EXPECT_EQ(ReaMapStep(), 1);
    EXPECT_FALSE(ReaL3FrameMode(REA_L3_SNAP_L1, true, false));
    ReaL3FrameMode(REA_L3_SNAP_L1, false, false);
    EXPECT_EQ(ReaMapStep(), 2);
    ReaMapStepSet(0);
}

TEST(ReaMapRotation, SelectSkipsOff) {
    ReaModTestScope scope;
    EXPECT_EQ(ReaMapConfigFix(0), 1);
    EXPECT_EQ(ReaMapConfigFix(2), 2);
}
