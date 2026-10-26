#include <gtest/gtest.h>

#include <algorithm>

#include "rea_unstuck.hpp"

// 0.0.0.35a: the climb jump clears the sewer channel's 63..83-unit walkway ledge under 0.5/frame gravity.
TEST(ReaUnstuck, ClimbJumpClearsChannelLedge) {
    for (float ledge : {40.0f, 63.0f, 83.0f, 95.0f}) {
        float vy = ReaClimbVyFor(ledge);
        float y = 0.0f, apex = 0.0f;
        while (vy > 0.0f) {
            y += vy;
            vy -= 0.5f;
            apex = std::max(apex, y);
        }
        EXPECT_GT(apex, ledge + 8.0f) << ledge;
    }
    EXPECT_LE(ReaClimbVyFor(500.0f), 11.0f);
}
