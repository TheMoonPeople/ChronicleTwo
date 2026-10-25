#include <gtest/gtest.h>

#include "gamedata.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"
#include "rea_stash.hpp"

namespace {

CGameDataUsed Item(int no, int count) {
    CGameDataUsed item{};
    item.item_no = static_cast<s16>(no);
    item.used_type = USED_ITEM_TYPE_ITEM;
    item.data.item.num = static_cast<s16>(count);
    return item;
}

} // namespace

TEST(ReaStack, CapFormulaFirstPickTwentyFiveThenTenToTwoFifty) {
    EXPECT_EQ(ReaStackCapFor(99, 0), 99);
    EXPECT_EQ(ReaStackCapFor(99, 1), 124);
    EXPECT_EQ(ReaStackCapFor(99, 2), 134);
    EXPECT_EQ(ReaStackCapFor(99, 15), 250);
    EXPECT_EQ(ReaStackCapFor(99, 40), 250);
    EXPECT_EQ(ReaStackCapFor(1, 5), 1);   // unstackable stays unstackable
    EXPECT_EQ(ReaStackCapFor(0, 5), 0);
    EXPECT_EQ(ReaStackCapFor(255, 3), 255); // never lowers a base
}

TEST(ReaStash, KeyItemsRefusedEverythingElseAllowed) {
    EXPECT_FALSE(ReaStashAllowedType(ITEM_DATA_KEY_ITEM));
    EXPECT_TRUE(ReaStashAllowedType(ITEM_DATA_KEY_ITEM - 1));
    EXPECT_TRUE(ReaStashAllowedType(1));
}

TEST(ReaStash, MoveTopsUpThenFillsAndHonoursLimit) {
    CGameDataUsed dst[3] = {Item(5, 90), CGameDataUsed{}, CGameDataUsed{}};
    CGameDataUsed src = Item(5, 30);
    EXPECT_EQ(ReaStashMove(src, dst, 3, 99, 1000), 30);
    EXPECT_EQ(dst[0].data.item.num, 99);
    EXPECT_EQ(dst[1].item_no, 5);
    EXPECT_EQ(dst[1].data.item.num, 21);
    EXPECT_LE(src.item_no, 0);

    CGameDataUsed limited = Item(7, 50);
    EXPECT_EQ(ReaStashMove(limited, dst, 3, 99, 10), 10);
    EXPECT_EQ(dst[2].data.item.num, 10);
    EXPECT_EQ(limited.data.item.num, 40);
}

TEST(ReaStash, FullStashMovesNothingUnstackableMovesWhole) {
    CGameDataUsed dst[1] = {Item(9, 1)};
    CGameDataUsed src = Item(3, 1);
    EXPECT_EQ(ReaStashMove(src, dst, 1, 1, 1), 0);
    EXPECT_EQ(src.item_no, 3);
    CGameDataUsed open[1] = {};
    EXPECT_EQ(ReaStashMove(src, open, 1, 1, 1), 1);
    EXPECT_EQ(open[0].item_no, 3);
}

TEST(ReaStash, SeatProximity) {
    EXPECT_TRUE(ReaStashNearSeat(40.0f, -170.0f));
    EXPECT_TRUE(ReaStashNearSeat(80.0f, -150.0f));
    EXPECT_FALSE(ReaStashNearSeat(40.0f, 170.0f));
    EXPECT_FALSE(ReaStashNearSeat(-40.0f, 0.0f));
}

TEST(ReaRoguelike, ExportImportClampsAndRestores) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    ReaRoguelikePick(ReaChoice::StackSize);
    ReaRoguelikePick(ReaChoice::StackSize);
    const ReaRoguelikeState saved = ReaRoguelikeExport();
    EXPECT_EQ(saved.levels[static_cast<int>(ReaChoice::StackSize)], 2);
    EXPECT_EQ(ReaStackCap(99), 134);
    ReaRoguelikeImport(ReaRoguelikeState{});
    EXPECT_EQ(ReaStackCap(99), 99);
    ReaRoguelikeImport(saved);
    EXPECT_EQ(ReaStackCap(99), 134);
    ReaRoguelikeState huge = saved;
    huge.levels[static_cast<int>(ReaChoice::StackSize)] = 9999;
    ReaRoguelikeImport(huge);
    EXPECT_EQ(ReaStackCap(99), 250);
    ReaRoguelikeResetForTest();
}
