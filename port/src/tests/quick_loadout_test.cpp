#include "common.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <string>

#include "gamedata.hpp"
#include "platform/paths.hpp"
#include "platform_fixture.hpp"
#include "quick_loadout.hpp"
#include "stubs/gamedata.hpp"
#include "userdata.hpp"

namespace fs = std::filesystem;

TEST(QuickLoadout, SlotsAreWrittenUnderAnyUserName) {
    constexpr int   kItem = 2;
    const fs::path  previous_root = PathsSaveRoot();
    const fs::path  root = fs::temp_directory_path() / std::format("dc2_loadout_{}", dc::test::ProcessId()) / fs::path(u8"Пётр 日本");
    const CGameData previous_data = GameItemDataManage;
    const auto      previous_index = local_itemdatano_converttable[kItem];
    fs::create_directories(root);
    PathsSetSaveRoot(root);
    CDataCommon record{};
    record.type = ITEM_DATA_MAX_MELEE;
    GameItemDataManage.common_data = &record;
    GameItemDataManage.common_num = 1;
    local_itemdatano_converttable[kItem] = 0;

    CGameDataUsed sword;
    sword.item_no = kItem;
    sword.used_type = USED_ITEM_TYPE_WEAPON;
    std::snprintf(sword.data.weapon.name, sizeof(sword.data.weapon.name), "Sword");
    EXPECT_NO_THROW(EXPECT_TRUE(PortQuickLoadoutAssign(&sword, 1)));
    std::ifstream file(root / "quick_loadout.txt");
    EXPECT_EQ((std::string(std::istreambuf_iterator<char>(file), {})), "0 1 2 53776f7264\n");

    file.close();
    local_itemdatano_converttable[kItem] = previous_index;
    GameItemDataManage = previous_data;
    PathsSetSaveRoot(previous_root);
    std::error_code error;
    fs::remove_all(root.parent_path(), error);
}
