#include <gtest/gtest.h>

#include "rea_mod.hpp"
#include "rea_poison.hpp"

TEST(ReaPoison, ClearsBelowFiveHp) {
    ReaModTestScope scope;
    EXPECT_TRUE(ReaPoisonClears(1.0f));
    EXPECT_TRUE(ReaPoisonClears(4.9f));
    EXPECT_FALSE(ReaPoisonClears(5.0f));
    EXPECT_FALSE(ReaPoisonClears(120.0f));
}

TEST(ReaPoison, RetailKeepsPoison) {
    EXPECT_FALSE(ReaPoisonClears(1.0f));
}