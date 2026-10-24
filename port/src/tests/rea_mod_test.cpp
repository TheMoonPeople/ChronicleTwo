#include "common.h"
#include <gtest/gtest.h>

#include "dng_object.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"

// REA mod features (C:/REA/build/PORT_PLAN_REA.md). Each test opts into the REA settings for its own scope.

TEST(ReaMod, DropsWaitSixtySecondsOnlyWhileEnabled) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_drops_60s);
    float     position[4] = {0, 0, 0, 1};
    float     velocity[4] = {0, 0, 0, 0};
    CPullItem pickup{};
    for (int kind : {PULL_ITEM_MONEY, PULL_ITEM_MONEY_LARGE, PULL_ITEM_ITEM, PULL_ITEM_ITEM2, PULL_ITEM_BADGE}) {
        pickup.SetItem(position, velocity, kind);
        EXPECT_EQ(pickup.wait_time, 3600) << kind;
    }
    g_rea_force_retail = true;
    pickup.SetItem(position, velocity, PULL_ITEM_MONEY);
    EXPECT_EQ(pickup.wait_time, 180);
    pickup.SetItem(position, velocity, PULL_ITEM_ITEM);
    EXPECT_EQ(pickup.wait_time, 300);
}
