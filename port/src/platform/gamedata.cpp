// clang-format off
#include "platform/native_config.hpp"
// clang-format on

#include "common.h"
#include "mw_runtime.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>

#include "dataread.hpp"
#include "gamedata.hpp"
#include "mainloop.hpp"
#include "menucommon.hpp"
#include "mg_memory.hpp"
#include "savedata.hpp"
#include "text/bounded.hpp"
#include "userdata.hpp"

s8 etcitem_spectol_table[0x1A9][2] = {
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {11, 2},
    {11, 2},
    {11, 2},
    {0,  2},
    {11, 2},
    {11, 2},
    {6,  2},
    {3,  2},
    {2,  2},
    {6,  2},
    {11, 2},
    {5,  2},
    {2,  2},
    {1,  2},
    {5,  2},
    {1,  2},
    {11, 2},
    {11, 2},
    {10, 2},
    {4,  2},
    {3,  2},
    {0,  2},
    {2,  2},
    {4,  2},
    {0,  2},
    {1,  2},
    {1,  2},
    {4,  2},
    {11, 2},
    {10, 2},
    {4,  2},
    {5,  2},
    {1,  1},
    {1,  1},
    {4,  2},
    {0,  2},
    {4,  2},
    {10, 2},
    {10, 2},
    {2,  2},
    {3,  2},
    {5,  2},
    {0,  2},
    {0,  2},
    {4,  2},
    {4,  2},
    {1,  2},
    {4,  2},
    {3,  2},
    {3,  2},
    {6,  2},
    {3,  2},
    {11, 2},
    {1,  1},
    {0,  2},
    {0,  2},
    {0,  2},
    {3,  2},
    {4,  2},
    {4,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {3,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {4,  2},
    {4,  2},
    {4,  2},
    {3,  2},
    {6,  2},
    {0,  2},
    {1,  2},
    {5,  2},
    {11, 2},
    {5,  2},
    {0,  2},
    {0,  2},
    {2,  2},
    {3,  2},
    {2,  2},
    {2,  2},
    {2,  2},
    {2,  2},
    {5,  2},
    {5,  2},
    {4,  2},
    {1,  2},
    {1,  2},
    {2,  2},
    {3,  2},
    {0,  2},
    {11, 2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {6,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {11, 2},
    {0,  2},
    {6,  2},
    {6,  2},
    {1,  2},
    {0,  2},
    {11, 2},
    {10, 1},
    {7,  2},
    {5,  2},
    {1,  2},
    {7,  2},
    {11, 2},
    {0,  2},
    {4,  2},
    {0,  2},
    {1,  2},
    {2,  2},
    {3,  2},
    {5,  2},
    {7,  2},
    {4,  2},
    {6,  2},
    {0,  2},
    {10, 0},
    {11, 2},
    {5,  2},
    {11, 2},
    {10, 1},
    {11, 2},
    {6,  2},
    {11, 2},
    {11, 2},
    {11, 2},
    {3,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {0,  2},
    {1,  1},
    {1,  1},
    {7,  2},
    {1,  1},
    {6,  2},
    {6,  2},
    {7,  2},
    {4,  2},
    {0,  2},
    {6,  2},
    {6,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {2,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {7,  2},
    {0,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  1},
    {0,  2},
    {0,  3},
    {4,  2},
    {4,  2},
    {4,  2},
    {0,  2},
    {0,  2},
    {0,  2},
    {4,  2},
    {4,  2},
    {4,  2},
    {10, 2},
    {10, 2},
    {10, 2},
    {10, 2},
    {10, 2},
    {10, 2},
    {2,  2},
    {2,  2},
    {2,  2},
    {3,  2},
    {3,  2},
    {3,  2},
    {5,  2},
    {5,  2},
    {5,  2},
    {0,  2},
    {0,  2},
    {0,  2},
    {0,  2},
    {0,  2},
    {0,  2},
    {1,  1},
    {1,  1},
    {1,  1},
    {1,  2},
};

/**
 *
 * Common item entry receiving script values.
 *
 */
CDataCommon *comdatapt;

/**
 *
 * Number of common item entries parsed.
 *
 */
int comdatapt_num;

CDataWeapon *SpiWeaponPt;

CDataItem *SpiItemPt;

CDataAttach *SpiAttach;

CDataRoboPart *SpiRoboPart;

CDataBreedFish *SpiFish;

CGameData GameItemDataManage;

/**
 *
 * Common records for the master item catalog.
 *
 */
CDataCommon local_com_itemdata[ITEM_COMMON_DATA_MAX];

/**
 *
 * Usable item records loaded from item data scripts.
 *
 */
CDataItem local_itemdata[ITEM_USABLE_DATA_MAX];

/**
 *
 * Weapon records loaded from weapon data scripts.
 *
 */
CDataWeapon local_weapondata[ITEM_WEAPON_DATA_MAX];

/**
 *
 * Attachment records loaded from attachment data scripts.
 *
 */
CDataAttach local_attachdata[ITEM_ATTACH_DATA_MAX];

/**
 *
 * Ridepod part records loaded from part data scripts.
 *
 */
CDataRoboPart local_robodata[ITEM_ROBO_DATA_MAX];

/**
 *
 * Breedable fish records loaded from fish data scripts.
 *
 */
CDataBreedFish local_fishdata[ITEM_FISH_DATA_MAX];

/**
 *
 * Guard values loaded from guard data scripts.
 *
 */
short local_guarddata[ITEM_GUARD_DATA_MAX];

/**
 *
 * Lookup from item numbers to common-record indices.
 *
 */
short local_itemdatano_converttable[ITEM_NO_MAX];

/**
 *
 * Command-message offsets offered for each item command group.
 *
 */
static signed char ItemCmdMsgTbl[33][8] = {
    {2,  3,  4,  9,  23, 26, 1,  -1},
    {9,  3,  1,  -1, 0,  0,  0,  0 },
    {10, 9,  26, 1,  -1, 0,  0,  0 },
    {15, 16, 5,  9,  1,  -1, 0,  0 },
    {5,  9,  1,  -1, 0,  0,  0,  0 },
    {30, 3,  1,  -1, 0,  0,  0,  0 },
    {2,  3,  9,  1,  -1, 0,  0,  0 },
    {3,  26, 34, -1, 0,  0,  0,  0 },
    {2,  9,  1,  -1, 0,  0,  0,  0 },
    {11, -1, 0,  0,  0,  0,  0,  0 },
    {12, -1, 0,  0,  0,  0,  0,  0 },
    {13, 5,  1,  -1, 0,  0,  0,  0 },
    {14, 45, 42, 9,  26, 1,  -1, 0 },
    {19, 5,  9,  1,  -1, 0,  0,  0 },
    {2,  3,  46, 26, 1,  -1, 0,  0 },
    {25, 9,  1,  -1, -1, 0,  0,  0 },
    {10, 22, 9,  26, 1,  -1, 0,  0 },
    {20, 5,  9,  1,  -1, 0,  0,  0 },
    {15, -1, 0,  0,  0,  0,  0,  0 },
    {16, -1, 0,  0,  0,  0,  0,  0 },
    {15, 16, -1, 0,  0,  0,  0,  0 },
    {29, -1, 0,  0,  0,  0,  0,  0 },
    {10, 3,  4,  9,  26, 1,  -1, 0 },
    {22, 9,  1,  -1, 0,  0,  0,  0 },
    {9,  1,  -1, 0,  0,  0,  0,  0 },
    {37, 9,  1,  -1, 0,  0,  0,  0 },
    {38, -1, 0,  0,  0,  0,  0,  0 },
    {43, 9,  1,  -1, 0,  0,  0,  0 },
    {44, 9,  1,  -1, 0,  0,  0,  0 },
    {15, 16, 1,  -1, 0,  0,  0,  0 },
    {47, -1, 0,  0,  0,  0,  0,  0 },
    {19, 20, 9,  1,  -1, 0,  0,  0 },
    {48, -1, 0,  0,  0,  0,  0,  0 },
};

CGameData *GetGameDataPt() {
    return &GameItemDataManage;
}

CDataItem::CDataItem() {
    use_flags = 0;
    action_flags = 0;
    value[0] = 0;
    value[1] = 0;
    value[2] = 0;
}

CDataAttach::CDataAttach() {
    memset(this, 0, sizeof(*this));
}

CDataWeapon::CDataWeapon() {
    memset(this, 0, sizeof(*this));
    durability = 20;
    levelup_exp = 20;
}

int CDataRoboPart::GetOffsetNo() { return this->offset_no; }

CDataBreedFish::CDataBreedFish() {
    memset(this, 0, sizeof(*this));
}

void CGameData::Initialize() {
    max_item_no = 0;
    common_data = local_com_itemdata;
    common_num = 0;
    item_data = local_itemdata;
    item_num = 0;
    weapon_data = local_weapondata;
    weapon_num = 0;
    guard_data = local_guarddata;
    guard_num = 0;
    attach_data = local_attachdata;
    attach_num = 0;
    robo_data = local_robodata;
    robo_num = 0;
    fish_data = local_fishdata;
    fish_num = 0;
    InitItemMes(1, 1);
}

/**
 *
 * Loads and interprets a game item data script.
 *
 */
int LoadGameDataAnalyze(char *name);

int CGameData::LoadData() {
    int item_no = {};

    Initialize();
    comdatapt = common_data;
    comdatapt_num = 0;
    memset(local_itemdatano_converttable, -1, sizeof(local_itemdatano_converttable));
    LoadGameDataAnalyze("comdat.cfg.json");
    LoadGameDataAnalyze("wepdat.cfg.json");
    LoadGameDataAnalyze("itemdat.cfg.json");
    LoadGameDataAnalyze("atdat.cfg.json");
    LoadGameDataAnalyze("robodat.cfg.json");
    LoadGameDataAnalyze("fishdat.cfg.json");
    LoadGameDataAnalyze("grddat.cfg.json");
    item_no = 0;
    common_num = comdatapt_num;
    max_item_no = 0;

    do {
        if (0 <= local_itemdatano_converttable[item_no]) {
            max_item_no = item_no;
        }

        item_no += 1;
    } while (item_no < ITEM_NO_MAX);

    return unk_0;
}

void CGameData::InitItemMes(int clear, int unused) {
    int index = {};

    if (clear != 0) {

        clear = 0;
        index = 0;

        do {
            clear += 8;
            local_com_itemdata[index].name = nullptr;
            local_com_itemdata[index + 1].name = nullptr;
            local_com_itemdata[index + 2].name = nullptr;
            local_com_itemdata[index + 3].name = nullptr;
            local_com_itemdata[index + 4].name = nullptr;
            local_com_itemdata[index + 5].name = nullptr;
            local_com_itemdata[index + 6].name = nullptr;
            local_com_itemdata[index + 7].name = nullptr;
            index += 8;
        } while (clear < ITEM_COMMON_DATA_MAX);
    }
}

CDataCommon *CGameData::GetCommonData(int item_no) {
    short index = {};

    if (item_no <= 0 || item_no > ITEM_NO_MAX - 1) {
        return nullptr;
    }

    index = local_itemdatano_converttable[item_no];

    if (index < 0) {
        return nullptr;
    }

    return common_data + index;
}

int CGameData::GetDataType(int item_no) {
    CDataCommon *common = GetCommonData(item_no);

    if (common != nullptr) {
        return common->type;
    }

    return 0U;
}

int CGameData::GetDataTypeStartListNo(int type) {
    if (common_data == nullptr) {
        return 0;
    }
    for (std::size_t index = 0; index < common_num; ++index) {
        if (common_data[index].type == type) {
            return common_data[index].item_no;
        }
    }

    return 0;
}

CDataCommon *GetCommonItemData(int item_no) {
    return GameItemDataManage.GetCommonData(item_no);
}

CDataItem *GetItemInfoData(int item_no) {
    return GameItemDataManage.GetItemData(item_no);
}

CDataWeapon *GetWeaponInfoData(int item_no) {
    return GameItemDataManage.GetWeaponData(item_no);
}

CDataRoboPart *GetRoboPartInfoData(int item_no) {
    return GameItemDataManage.GetRoboData(item_no);
}

CDataBreedFish *GetBreedFishInfoData(int item_no) {
    return GameItemDataManage.GetFishData(item_no);
}

std::optional<std::string> ItemFileName(int item_no, int variant) {
    CDataCommon *record = GetCommonItemData(item_no);
    if (record == nullptr) {
        return std::nullopt;
    }
    std::string name(dc2::text::View(record->file_name));
    CSaveData  *save_data = GetSaveData();
    if ((record->type == ITEM_DATA_MAX_CLOTHES || record->type == ITEM_DATA_MONICA_CLOTHES) &&
        save_data != nullptr && save_data->GetBitFlag(SAVE_FLAG_COSTUME_UNLOCK) != 0) {
        name += 't';
    }
    if (variant == 1) {
        name += ".gltf";
    }
    return name;
}

std::optional<std::string> ItemFilePath(int item_no, int variant) {
    CDataCommon *record = GetCommonItemData(item_no);
    auto         name = ItemFileName(item_no, 0);
    if (record == nullptr || !name) {
        return std::nullopt;
    }
    const int type = ConvertUsedItemType(record->type);
    if (variant == 1 && type == USED_ITEM_TYPE_WEAPON) {
        return "wep_t/" + *name + "_item.gltf";
    }
    if (variant == 1 && (record->type == ITEM_DATA_ROBO_ARM || record->type == ITEM_DATA_ROBO_LEG)) {
        return "wep_t/" + *name + ".gltf";
    }
    const char *directory = type == USED_ITEM_TYPE_WEAPON || type == USED_ITEM_TYPE_COSTUME
                                ? "mainchr/"
                            : type == USED_ITEM_TYPE_ROBO_PART ? "dungeon/robo/"
                                                               : "item/";
    return std::string(directory) + *name + ".gltf";
}

int GetItemDataType(int item_no) {
    return GameItemDataManage.GetDataType(item_no);
}

unsigned int GetItemDataAttribute(int item_no) {
    CDataCommon *record = {};

    record = GameItemDataManage.GetCommonData(item_no);

    if (record != nullptr) {
        return record->attribute;
    }

    return 0;
}

int ConvertUsedItemType(int item_type) {
    int type = {};

    type = USED_ITEM_TYPE_NONE;

    if (item_type > ITEM_DATA_NONE && item_type < ITEM_DATA_MAX_CLOTHES) {
        type = USED_ITEM_TYPE_WEAPON;
    } else if (item_type >= ITEM_DATA_MAX_CLOTHES && item_type < ITEM_DATA_ROBO_CORE) {
        type = USED_ITEM_TYPE_COSTUME;
    } else if (item_type > ITEM_DATA_ROBO_CORE && item_type <= ITEM_DATA_ROBO_ENERGY_PACK) {
        type = USED_ITEM_TYPE_ROBO_PART;
    } else if ((item_type >= ITEM_DATA_CRYSTAL && item_type <= ITEM_DATA_COIN) || item_type == ITEM_DATA_MONSTER_DROP) {
        type = USED_ITEM_TYPE_ATTACH;
    } else if (item_type == ITEM_DATA_ROBO_CORE || item_type >= ITEM_DATA_GEORAMA_MATERIAL) {
        type = USED_ITEM_TYPE_ITEM;
    }

    if (item_type == ITEM_DATA_GIFT_BOX) {
        type = USED_ITEM_TYPE_GIFT_BOX;
    } else if (item_type == ITEM_DATA_FISH) {
        type = USED_ITEM_TYPE_FISH;
    } else if (item_type == ITEM_DATA_BOILED) {
        type = USED_ITEM_TYPE_BOILED;
    }

    return type;
}

int GetItemMessageNo(int item_no, int message_kind) {
    static short msg_offsettbl[3] = {0, 10000, 0};
    CDataCommon *record = {};

    record = GameItemDataManage.GetCommonData(item_no);

    if (record == nullptr) {
        return -1;
    }

    return record->message_no + msg_offsettbl[message_kind];
}

char *GetItemMessage(int item_no) {
    CDataCommon *record = {};

    record = GameItemDataManage.GetCommonData(item_no);

    if (record != nullptr) {
        return record->name;
    }

    return nullptr;
}

int GetItemIconNo(int item_no) {
    CDataCommon *common = GameItemDataManage.GetCommonData(item_no);

    if (common != nullptr) {
        return common->icon_no;
    }

    return -1;
}

void SetItemSpectolPoint(int item_no, ATTACH_USED *used, int multiplier) {
    int index = {};
    int list_no = {};
    int points = {};

    if (item_no > 0 && item_no <= static_cast<int>(std::size(etcitem_spectol_table)) && used != nullptr) {
        index = item_no - 1;
        list_no = etcitem_spectol_table[index][0];
        points = etcitem_spectol_table[index][1];

        if (list_no < 8) {
            used->attribute[list_no] = points * multiplier;
        }

        if (list_no >= 10) {
            used->status[list_no - 10] = points * multiplier;
        }
    }
}

int ItemCmdMsgSet(int group, int *messages) {
    int count = {};
    int i = {};

    count = 0;

    for (i = 0; i < 8; i++) {
        messages[i] = ItemCmdMsgTbl[group][i] + 5000;

        if (messages[i] < 5000) {
            break;
        }

        count++;
    }

    messages[i] = -1;
    return count;
}

int GetMenuCommandMsg(int item_no, int *message_list) {
    int count = {};
    int type = {};

    count = 0;
    type = GetItemDataType(item_no);

    switch (type) {
        case ITEM_DATA_MAX_MELEE:
        case ITEM_DATA_MAX_GUN:
        case ITEM_DATA_MONICA_MELEE:
        case ITEM_DATA_MONICA_MAGIC:
            count = ItemCmdMsgSet(0, message_list);

            if (item_no == ITEM_ID_FISHING_ROD || item_no == ITEM_ID_LURE_ROD) {
                count = ItemCmdMsgSet(14, message_list);
            }

            break;
        case ITEM_DATA_MAX_CLOTHES:
        case ITEM_DATA_MAX_HAT:
        case ITEM_DATA_MAX_SHOES:
        case ITEM_DATA_MONICA_CLOTHES:
        case ITEM_DATA_MONICA_ACCESSORY:
        case ITEM_DATA_MONICA_BOOTS:
            count = ItemCmdMsgSet(8, message_list);
            break;
        case ITEM_DATA_CRYSTAL:
        case ITEM_DATA_GEM:
        case ITEM_DATA_MONSTER_DROP:
            count = ItemCmdMsgSet(1, message_list);
            break;
        case ITEM_DATA_COIN:
            count = ItemCmdMsgSet(24, message_list);
            break;
        case ITEM_DATA_SPECTOL:
            count = ItemCmdMsgSet(5, message_list);
            break;
        case ITEM_DATA_ROBO_CORE:
            count = ItemCmdMsgSet(7, message_list);
            break;
        case ITEM_DATA_ROBO_BODY:
        case ITEM_DATA_ROBO_LEG:
            count = ItemCmdMsgSet(2, message_list);
            break;
        case ITEM_DATA_ROBO_ARM:
            count = ItemCmdMsgSet(22, message_list);
            break;
        case ITEM_DATA_ROBO_ENERGY_PACK:
            count = ItemCmdMsgSet(16, message_list);
            break;
        case ITEM_DATA_RECOVERY:
            count = ItemCmdMsgSet(3, message_list);
            break;
        case ITEM_DATA_GEORAMA_MATERIAL:
        case ITEM_DATA_THROWING:
        case ITEM_DATA_POWDER:
        case ITEM_DATA_AMULET:
        case ITEM_DATA_DUNGEON_KEY:
        case ITEM_DATA_KEY_ITEM:
        case ITEM_DATA_ETC:
            if (item_no == ITEM_ID_MELEE_REPAIR) {
                count = ItemCmdMsgSet(13, message_list);
            } else if (item_no == ITEM_ID_GUN_REPAIR || item_no == ITEM_ID_MAGIC_REPAIR) {
                count = ItemCmdMsgSet(17, message_list);
            } else if (item_no == ITEM_ID_RIDEPOD_FUEL) {
                count = ItemCmdMsgSet(23, message_list);
            } else if (item_no == ITEM_ID_FRUIT_OF_EDEN) {
                count = ItemCmdMsgSet(20, message_list);
            } else if (item_no == ITEM_ID_POTATO_PIE) {
                count = ItemCmdMsgSet(18, message_list);
            } else if (item_no == ITEM_ID_WITCH_PARFAIT) {
                count = ItemCmdMsgSet(19, message_list);
            } else if (item_no == ITEM_ID_NOTEBOOK) {
                count = ItemCmdMsgSet(21, message_list);
            } else if (item_no == ITEM_ID_HEART_THROB_CHERRY || item_no == ITEM_ID_MELLOW_BANANA || item_no == ITEM_ID_RESURRECTION_POWDER) {
                count = ItemCmdMsgSet(3, message_list);
            } else if (item_no == ITEM_ID_INSIDE_SCOOP_MEMO) {
                count = ItemCmdMsgSet(26, message_list);
            } else if (item_no == ITEM_ID_SHIELD_KIT) {
                count = ItemCmdMsgSet(25, message_list);
            } else if (item_no == ITEM_ID_ESCAPE_POWDER) {
                count = ItemCmdMsgSet(27, message_list);
            } else if (item_no == ITEM_ID_SEAL_BREAKING_SCROLL) {
                count = ItemCmdMsgSet(28, message_list);
            } else if (item_no == ITEM_ID_MONSTER_NOTES) {
                count = ItemCmdMsgSet(30, message_list);
            } else if (item_no == ITEM_ID_LEVEL_UP_POWDER) {
                count = ItemCmdMsgSet(31, message_list);
            } else {
                count = ItemCmdMsgSet(4, message_list);
            }

            break;
        case ITEM_DATA_AQUARIUM:
            count = ItemCmdMsgSet(9, message_list);
            break;
        case ITEM_DATA_BADGE_BOX:
            count = ItemCmdMsgSet(10, message_list);
            break;
        case ITEM_DATA_GIFT_BOX:
            count = ItemCmdMsgSet(11, message_list);
            break;
        case ITEM_DATA_FISH:
            count = ItemCmdMsgSet(12, message_list);
            break;
        case ITEM_DATA_LURE:
            count = ItemCmdMsgSet(15, message_list);
            break;
        case ITEM_DATA_BOILED:
            count = ItemCmdMsgSet(29, message_list);
            break;
    }

    return count;
}

int CheckItemEquip(int chara, int item_no) {
    if (GetItemInfoData(item_no) == nullptr) {
        return false;
    }

    if (item_no == ITEM_ID_GUN_REPAIR) {
        if (chara != USER_CHARA_MAX) {
            return false;
        }
    } else if (item_no == ITEM_ID_MAGIC_REPAIR) {
        if (chara != USER_CHARA_MONICA) {
            return false;
        }
    } else if (item_no == ITEM_ID_CAMERA) {
        if (chara != USER_CHARA_MAX) {
            return false;
        }
    }

    return true;
}

int SearchItemByName(char *name) {
    int          item_no = {};
    CDataCommon *record = {};

    for (item_no = 1; item_no < ITEM_NO_MAX; item_no++) {
        record = GetCommonItemData(item_no);

        if (record != nullptr) {
            char *item_name = record->name;

            if (item_name != nullptr && strcmp(item_name, name) == 0) {
                return item_no;
            }
        }
    }

    return -1;
}

int GetRidePodCore(int index) {
    static s16 table[8] = {ITEM_ID_CORE, ITEM_ID_IMPROVED_CORE, ITEM_ID_CORE_II, ITEM_ID_CORE_III,
                           ITEM_ID_SUPER_CORE, ITEM_ID_HYPER_CORE, ITEM_ID_MASTER_GRADE_CORE, -1};

    if (index < 0 || index > 6) {
        return 0;
    }

    return table[index];
}

/**
 *
 * Clears item use effect flags and values.
 *
 */
static void Init_USEITEM_EFFECT(USEITEM_EFFECT *effect) {
    effect->target_flags = 0;
    effect->use_flags = 0;
    effect->action_flags = 0;
    effect->value[3] = 0;
    effect->value[2] = 0;
    effect->value[1] = 0;
    effect->value[0] = 0;
}

int GetUsedItemAfterEffect(int item_no, USEITEM_EFFECT *effect) {
    CDataItem *data = {};

    Init_USEITEM_EFFECT(effect);
    data = GetItemInfoData(item_no);

    if (data == nullptr || effect == nullptr) {
        return false;
    }

    effect->action_flags = data->action_flags;
    effect->use_flags = data->use_flags;
    effect->target_flags = data->target_flags;
    effect->value[0] = data->value[0];
    effect->value[1] = data->value[1];
    effect->value[2] = data->value[2];
    return true;
}

void CItemUseTarget::SetPtr(int new_type, void *new_ptr) {
    type = new_type;
    target.data = nullptr;

    if (type == ITEM_USE_TARGET_CHARA) {
        target.data = new_ptr;
    }

    if (type == ITEM_USE_TARGET_ITEM) {
        target.data = new_ptr;
    }

    if (type == ITEM_USE_TARGET_ROBO) {
        target.data = new_ptr;
    }

    if (type == ITEM_USE_TARGET_MONSTER) {
        target.data = new_ptr;
    }
}

// clang-format off
// nlohmann must precede the game headers, whose macros it would otherwise see.
// clang-format on

#include "common.h"
#include "mw_runtime.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <map>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "arena_root.hpp"
#include "dataread.hpp"
#include "gamedata.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "menucommon.hpp"
#include "mg_memory.hpp"
#include "platform/arena.hpp"
#include "stubs/gamedata.hpp"

namespace {
/**
 * Key of the arena root holding the loaded item names.
 */
char message_root;

/**
 * Values one COM row gives a common item record.
 */
struct CommonRecord {
    int                        item_no;         /**< Item number the record describes. */
    int                        type;            /**< Item type. */
    int                        list_no;         /**< Entry of the item in its family's table. */
    int                        active_set;      /**< Non-zero when the item can be set as an active item. */
    int                        stack_num;       /**< Count one stack holds. */
    int                        max_num;         /**< Largest count one owned entry holds, before the weapon limit. */
    int                        icon_texture_no; /**< Texture of the item's icon. */
    int                        icon_no;         /**< Menu icon of the item. */
    int                        message_no;      /**< Base number of the item's messages. */
    std::optional<std::string> file_name;       /**< Base name of the item's model files, when given. */
    int                        attribute;       /**< ITEM_ATTRIBUTE bits. */
};

/**
 * Typed contents of an item_common document.
 */
struct CommonTable {
    std::optional<int>        count;   /**< COMINIT count, which also restarts the table when given. */
    std::vector<CommonRecord> records; /**< Records in table order. */
};

/**
 * Values the seven rows of one weapon give its record.
 */
struct WeaponRecord {
    int                               durability;           /**< Starting durability gauge. */
    int                               levelup_exp;          /**< Experience needed to level up. */
    std::array<int, 2>                status;               /**< Starting first two parameters. */
    std::array<int, 2>                status_max;           /**< Limits of the first two parameters. */
    std::array<int, 8>                attribute;            /**< Starting attribute parameters. */
    std::array<int, 8>                attribute_max;        /**< Limits of the attribute parameters. */
    float                             initial_fusion_point; /**< Synthesis points granted at creation. */
    int                               pallet_color;         /**< Colour palette of the model. */
    int                               unk_47;               /**< Value stored in CDataWeapon::unk_47. */
    int                               fusion_point;         /**< Synthesis points gained per level. */
    int                               special;              /**< Special ability bits. */
    std::optional<int>                attack_type;          /**< Attack type, or none for 0. */
    std::optional<int>                model_no;             /**< Model number, or none for 0. */
    std::array<int, 3>                buildup_weapon;       /**< Weapons this weapon builds up into. */
    std::optional<std::array<int, 3>> buildup_monster;      /**< Monsters required to build up, when given. */
};

/**
 * Effect values one ITEM row gives a usable item.
 */
struct UsableItemRecord {
    int                item_no;      /**< Item number. */
    int                use_flags;    /**< Use effects, before the cure-all bit expands. */
    int                action_flags; /**< ITEM_ACTION_FLAG bits. */
    int                target_flags; /**< ITEM_TARGET_FLAG bits. */
    std::array<int, 3> value;        /**< Effect amounts. */
};

/**
 * Values the three rows of one attachment give its record.
 */
struct AttachmentRecord {
    std::array<int, 2> status;    /**< First two parameters added to a weapon. */
    std::array<int, 8> attribute; /**< Attribute parameters added to a weapon. */
    int                special;   /**< Special ability bits. */
};

/**
 * Values one RB_PARTS row gives a ridepod part; which are set depends on the part type.
 */
struct RidepodPartRecord {
    int                item_no;      /**< Item number. */
    int                type;         /**< Part type: 0 body, 1 arm, 2 leg, 3 energy pack. */
    int                use_capacity; /**< Energy capacity used when fitted. */
    int                offset_no;    /**< Joint and sound file number. */
    int                defence;      /**< Defence of a type 0 part. */
    int                durability;   /**< Durability of a type 1 part. */
    int                attack;       /**< Attack of a type 1 part. */
    int                durable;      /**< Durable value of a type 1 part. */
    std::array<int, 8> attribute;    /**< Attribute parameters of a type 1 part. */
    int                attack_type;  /**< Attack type of a type 1 part. */
    int                unk_4;        /**< CDataRoboPart::unk_4 of a type 2 part. */
    int                move_type;    /**< Movement type of a type 2 part. */
    int                energy;       /**< Energy of a type 3 part. */
};

/**
 * Values one FISH row gives a fish record.
 */
struct FishRecord {
    int                item_no;   /**< Item number. */
    float              size;      /**< Standard size. */
    int                unk_4;     /**< CDataBreedFish::unk_4. */
    int                battle;    /**< Base battle ability. */
    int                boost;     /**< Base boost ability. */
    int                endurance; /**< Base endurance. */
    int                tenacity;  /**< Base tenacity. */
    int                stamina;   /**< Base stamina. */
    std::optional<int> unk_10;    /**< CDataBreedFish::unk_10, when given. */
};

/**
 * Guard value one GRD row gives an item.
 */
struct GuardRecord {
    int item_no; /**< Item number. */
    int value;   /**< Guard value. */
};

/**
 * A table whose leading count command sets its loaded count independently of its rows.
 */
template <typename Row>
struct CountedTable {
    int              count; /**< Count the table's count command gives. */
    std::vector<Row> rows;  /**< Rows in script order. */
};

/**
 * Typed contents of any item table document.
 */
using ItemTable = std::variant<CommonTable, CountedTable<WeaponRecord>, CountedTable<UsableItemRecord>, CountedTable<AttachmentRecord>,
                               CountedTable<RidepodPartRecord>, CountedTable<FishRecord>, CountedTable<GuardRecord>>;

/**
 * Display name one MES_SYS row gives an item.
 */
struct ItemMessage {
    int                        item_no; /**< Item number. */
    std::optional<std::string> name;    /**< CP932 name, or none when the operand was not text. */
};

/**
 * Typed contents of an item_messages document.
 */
struct ItemMessages {
    std::vector<ItemMessage> messages; /**< Names in script order. */
};

/**
 * Reads a fixed-length integer array member.
 */
template <std::size_t N>
std::array<int, N> IntArray(const native_config::Json &object, const char *key) {
    return native_config::Ints<N>(object, key);
}

/**
 * Parses an item_common document.
 */
CommonTable ParseCommon(const native_config::Json &document) {
    using namespace native_config;
    CommonTable table{.count = OptionalInt(document, "count"), .records = {}};
    for (const auto &entry : Array(document, "records")) {
        CommonRecord record{.item_no = Int(entry, "item_no"), .type = Int(entry, "type"), .list_no = Int(entry, "list_no"), .active_set = Int(entry, "active_set"), .stack_num = Int(entry, "stack_num"), .max_num = Int(entry, "max_num"), .icon_texture_no = Int(entry, "icon_texture_no"), .icon_no = Int(entry, "icon_no"), .message_no = Int(entry, "message_no"), .file_name = OptionalText(entry, "file_name"), .attribute = Int(entry, "attribute")};
        if (record.file_name && record.file_name->size() >= sizeof(CDataCommon::file_name)) {
            throw std::runtime_error("file_name does not fit the common item record");
        }
        table.records.push_back(std::move(record));
    }
    return table;
}

/**
 * Parses a weapons document.
 */
CountedTable<WeaponRecord> ParseWeapons(const native_config::Json &document) {
    using namespace native_config;
    CountedTable<WeaponRecord> table{.count = Int(document, "count"), .rows = {}};
    for (const auto &weapon : Array(document, "weapons")) {
        const auto                       &special = At(weapon, "special");
        std::optional<std::array<int, 3>> monster;
        if (weapon.contains("buildup_monster")) {
            monster = IntArray<3>(weapon, "buildup_monster");
        }
        table.rows.push_back({.durability = Int(weapon, "durability"), .levelup_exp = Int(weapon, "levelup_exp"), .status = IntArray<2>(weapon, "status"), .status_max = IntArray<2>(weapon, "status_max"), .attribute = IntArray<8>(weapon, "attribute"), .attribute_max = IntArray<8>(weapon, "attribute_max"), .initial_fusion_point = Float(special, "initial_fusion_point"), .pallet_color = Int(special, "pallet_color"), .unk_47 = Int(special, "unk_47"), .fusion_point = Int(special, "fusion_point"), .special = Int(special, "special"), .attack_type = OptionalInt(special, "attack_type"), .model_no = OptionalInt(special, "model_no"), .buildup_weapon = IntArray<3>(weapon, "buildup_weapon"), .buildup_monster = monster});
    }
    return table;
}

/**
 * Parses an items document.
 */
CountedTable<UsableItemRecord> ParseItems(const native_config::Json &document) {
    using namespace native_config;
    CountedTable<UsableItemRecord> table{.count = Int(document, "count"), .rows = {}};
    for (const auto &item : Array(document, "items")) {
        table.rows.push_back({.item_no = Int(item, "item_no"), .use_flags = Int(item, "use_flags"), .action_flags = Int(item, "action_flags"), .target_flags = Int(item, "target_flags"), .value = IntArray<3>(item, "value")});
    }
    return table;
}

/**
 * Parses an attachments document.
 */
CountedTable<AttachmentRecord> ParseAttachments(const native_config::Json &document) {
    using namespace native_config;
    CountedTable<AttachmentRecord> table{.count = Int(document, "count"), .rows = {}};
    for (const auto &attachment : Array(document, "attachments")) {
        table.rows.push_back({.status = IntArray<2>(attachment, "status"), .attribute = IntArray<8>(attachment, "attribute"), .special = Int(attachment, "special")});
    }
    return table;
}

/**
 * Parses a ridepod_parts document, reading the fields its part type has.
 */
CountedTable<RidepodPartRecord> ParseRidepodParts(const native_config::Json &document) {
    using namespace native_config;
    CountedTable<RidepodPartRecord> table{.count = Int(document, "count"), .rows = {}};
    for (const auto &part : Array(document, "parts")) {
        RidepodPartRecord record{};
        record.item_no = Int(part, "item_no");
        record.type = Int(part, "type");
        record.use_capacity = Int(part, "use_capacity");
        record.offset_no = Int(part, "offset_no");
        switch (record.type) {
            case 0:
                record.defence = Int(part, "defence");
                break;
            case 1:
                record.durability = Int(part, "durability");
                record.attack = Int(part, "attack");
                record.durable = Int(part, "durable");
                record.attribute = IntArray<8>(part, "attribute");
                record.attack_type = Int(part, "attack_type");
                break;
            case 2:
                record.unk_4 = Int(part, "unk_4");
                record.move_type = Int(part, "move_type");
                break;
            case 3:
                record.energy = Int(part, "energy");
                break;
            default:
                break;
        }
        table.rows.push_back(record);
    }
    return table;
}

/**
 * Parses a fish document.
 */
CountedTable<FishRecord> ParseFish(const native_config::Json &document) {
    using namespace native_config;
    CountedTable<FishRecord> table{.count = Int(document, "count"), .rows = {}};
    for (const auto &fish : Array(document, "fish")) {
        table.rows.push_back({.item_no = Int(fish, "item_no"), .size = Float(fish, "size"), .unk_4 = Int(fish, "unk_4"), .battle = Int(fish, "battle"), .boost = Int(fish, "boost"), .endurance = Int(fish, "endurance"), .tenacity = Int(fish, "tenacity"), .stamina = Int(fish, "stamina"), .unk_10 = OptionalInt(fish, "unk_10")});
    }
    return table;
}

/**
 * Parses a guards document.
 */
CountedTable<GuardRecord> ParseGuards(const native_config::Json &document) {
    using namespace native_config;
    CountedTable<GuardRecord> table{.count = Int(document, "count"), .rows = {}};
    for (const auto &guard : Array(document, "guards")) {
        table.rows.push_back({.item_no = Int(guard, "item_no"), .value = Int(guard, "value")});
    }
    return table;
}

/**
 * Parses an item_messages document.
 */
ItemMessages ParseMessages(const native_config::Json &document) {
    using namespace native_config;
    CheckKind(document, "item_messages");
    ItemMessages messages;
    for (const auto &message : Array(document, "messages")) {
        messages.messages.push_back({.item_no = Int(message, "item_no"), .name = OptionalText(message, "name")});
    }
    return messages;
}

/**
 * Parser of one item table kind.
 */
struct ItemTableKind {
    const char *kind;                                        /**< Document kind. */
    ItemTable (*parse)(const native_config::Json &document); /**< Parses a document of the kind. */
};

/**
 * Parses a document with one kind's parser into the item table variant.
 */
template <auto Parse>
ItemTable ParseAs(const native_config::Json &document) {
    return Parse(document);
}

/**
 * Every item table kind LoadGameDataAnalyze accepts.
 */
constexpr std::array kItemTableKinds{
    ItemTableKind{.kind = "item_common",   .parse = ParseAs<ParseCommon>      },
    ItemTableKind{.kind = "weapons",       .parse = ParseAs<ParseWeapons>     },
    ItemTableKind{.kind = "items",         .parse = ParseAs<ParseItems>       },
    ItemTableKind{.kind = "attachments",   .parse = ParseAs<ParseAttachments> },
    ItemTableKind{.kind = "ridepod_parts", .parse = ParseAs<ParseRidepodParts>},
    ItemTableKind{.kind = "fish",          .parse = ParseAs<ParseFish>        },
    ItemTableKind{.kind = "guards",        .parse = ParseAs<ParseGuards>      },
};

/**
 * Parses an item table document of whichever item table kind it declares.
 */
ItemTable ParseItemTable(const native_config::Json &document) {
    const auto        found = document.is_object() ? document.find("kind") : document.end();
    const auto        kind = found != document.end() && found->is_string() ? found->get<std::string>() : std::string();
    const auto *const entry = std::ranges::find_if(kItemTableKinds, [&](const ItemTableKind &item) { return kind == item.kind; });
    if (entry == kItemTableKinds.end()) {
        native_config::CheckKind(document, "item table");
        throw std::runtime_error("configuration is not an item table document");
    }
    native_config::CheckKind(document, entry->kind);
    return entry->parse(document);
}

/**
 * Names the array of a document kind whose rows datapacks can extend.
 */
struct ExtendableKind {
    std::string_view kind;                        /**< Document kind. */
    const char      *rows;                        /**< Member holding the rows. */
    int              table = USED_ITEM_TYPE_NONE; /**< Item type whose list numbers place the rows, or none when each names its item. */
};

/**
 * Every document kind that datapacks can extend.
 */
constexpr std::array kExtendableKinds{
    ExtendableKind{.kind = "item_common", .rows = "records"},
    ExtendableKind{.kind = "weapons", .rows = "weapons", .table = USED_ITEM_TYPE_WEAPON},
    ExtendableKind{.kind = "items", .rows = "items"},
    ExtendableKind{.kind = "attachments", .rows = "attachments", .table = USED_ITEM_TYPE_ATTACH},
    ExtendableKind{.kind = "ridepod_parts", .rows = "parts"},
    ExtendableKind{.kind = "fish", .rows = "fish"},
    ExtendableKind{.kind = "guards", .rows = "guards"},
    ExtendableKind{.kind = "item_messages", .rows = "messages"},
};

/**
 * Returns the item type whose table an item's list number belongs to; gift boxes and boiled items share that of items.
 */
int TableOf(int item_type) {
    const int type = ConvertUsedItemType(item_type);
    return type == USED_ITEM_TYPE_GIFT_BOX || type == USED_ITEM_TYPE_BOILED ? static_cast<int>(USED_ITEM_TYPE_ITEM) : type;
}

/**
 * Returns how many entries the table of an item type has room for.
 */
int TableRoom(int table) {
    switch (table) {
        case USED_ITEM_TYPE_WEAPON:
            return ITEM_WEAPON_DATA_MAX;
        case USED_ITEM_TYPE_COSTUME:
            return ITEM_GUARD_DATA_MAX;
        case USED_ITEM_TYPE_ROBO_PART:
            return ITEM_ROBO_DATA_MAX;
        case USED_ITEM_TYPE_ATTACH:
            return ITEM_ATTACH_DATA_MAX;
        case USED_ITEM_TYPE_FISH:
            return ITEM_FISH_DATA_MAX;
        default:
            return ITEM_USABLE_DATA_MAX;
    }
}

/**
 * Returns the first list number behind those the common records use in a table.
 */
int NextListNumber(const native_config::Json &records, int table) {
    int next = 0;
    for (const auto &record : records) {
        if (TableOf(native_config::Int(record, "type")) == table) {
            next = std::max(next, native_config::Int(record, "list_no") + 1);
        }
    }
    return next;
}

/**
 * Lays the rows of an extending document over a complete one. A row changes the members it names of the item it names,
 * or adds the item. The game gives added items their list numbers, so packs need not agree on them.
 */
native_config::Json Extended(native_config::Json document, const native_config::Json &extension) {
    using namespace native_config;
    const auto        kind = Text(document, "kind");
    const auto *const entry = std::ranges::find(kExtendableKinds, kind, &ExtendableKind::kind);
    if (entry == kExtendableKinds.end()) {
        throw std::runtime_error("documents of this kind cannot extend others");
    }
    CheckKind(extension, kind);
    static_cast<void>(Array(document, entry->rows));
    Json      &rows = document[entry->rows];
    const bool placed = entry->table != USED_ITEM_TYPE_NONE;
    const int  listed = document.contains("count") ? Int(document, "count") : 0;
    int        count = std::max(listed, placed ? static_cast<int>(rows.size()) : 0);
    for (Json row : Array(extension, entry->rows)) {
        const int number = Int(row, "item_no");
        if (number <= 0 || number >= ITEM_NO_MAX) {
            throw std::runtime_error("item number " + std::to_string(number) + " is out of range");
        }
        row.erase("list_no");
        const CDataCommon *common = GameItemDataManage.GetCommonData(number);
        if (placed) {
            row.erase("item_no");
            if (common == nullptr || TableOf(common->type) != entry->table || common->list_no < 0 || rows.empty()) {
                throw std::runtime_error("item " + std::to_string(number) + " does not belong in a " + kind + " document");
            }
            const auto place = static_cast<std::size_t>(common->list_no);
            while (rows.size() <= place) {
                rows.push_back(Json(rows.back()));
            }
            rows[place].update(row, true);
            count = std::max(count, static_cast<int>(rows.size()));
            continue;
        }
        const auto same = std::ranges::find_if(rows, [&](const Json &other) { return Int(other, "item_no") == number; });
        const bool added = same == rows.end();
        Json       merged = added ? Json::object() : *same;
        const int  old_table = added || kind != "item_common" ? -1 : TableOf(Int(merged, "type"));
        merged.update(row, true);
        if (kind == "item_common") {
            if (const int table = TableOf(Int(merged, "type")); table != old_table) {
                const int next = NextListNumber(rows, table);
                if (next >= TableRoom(table)) {
                    throw std::runtime_error("there is no room for item " + std::to_string(number));
                }
                merged["list_no"] = next;
            }
        } else if (common != nullptr) {
            count = std::max(count, common->list_no + 1);
        }
        if (added) {
            rows.push_back(std::move(merged));
        } else {
            *same = std::move(merged);
        }
    }
    if (document.contains("count")) {
        document["count"] = count;
    }
    return document;
}

/**
 * Reports items that two extending documents name, as the later one then changes what the earlier one made.
 */
void ReportSharedItems(const native_config::Json &extension, const std::string &name, std::map<int, std::string> &owners) {
    for (const auto &row : native_config::Array(extension, "records")) {
        const int number = native_config::Int(row, "item_no");
        const auto [owner, first] = owners.try_emplace(number, name);
        if (!first) {
            CT_LOG_WARN(Config, "config: item {} is in {} and in {}; the second one wins", number, owner->second, name);
            owner->second = name;
        }
    }
}

/**
 * Reads the highest-priority valid document that stands for itself and lays the extending documents above it over it. An
 * extending document that does not fit is left out alone.
 */
template <typename T, typename Parser>
std::optional<T> ReadExtended(const std::string &relative, const Parser &parse) {
    std::vector<std::string> names;
    const auto               documents = native_config::Candidates(relative, names);
    std::vector<std::size_t> extensions;
    for (std::size_t index = 0; index < documents.size(); ++index) {
        try {
            const auto extends = documents[index]->is_object() ? documents[index]->find("extends") : documents[index]->end();
            if (extends != documents[index]->end() && *extends == true) {
                extensions.push_back(index);
                continue;
            }
            T table = parse(*documents[index]);
            if (extensions.empty()) {
                return table;
            }
            native_config::Json        complete = *documents[index];
            std::map<int, std::string> owners;
            for (const std::size_t extension : std::views::reverse(extensions)) {
                try {
                    native_config::Json next = Extended(complete, *documents[extension]);
                    table = parse(next);
                    if (complete["kind"] == "item_common") {
                        ReportSharedItems(*documents[extension], names[extension], owners);
                    }
                    complete = std::move(next);
                } catch (const std::exception &exception) {
                    native_config::Report(names[extension], exception.what());
                }
            }
            return table;
        } catch (const std::exception &exception) {
            native_config::Report(names[index], exception.what());
        }
    }
    native_config::Report(relative, documents.empty() ? "native configuration document missing" : "no document stands for itself");
    return std::nullopt;
}

/**
 * Reads the item table a game path names, with the additions of datapacks.
 */
std::optional<ItemTable> ReadItemTable(const std::string &game_name) {
    const auto  path = native_config::GamePath(game_name.c_str());
    std::string relative = path ? *path : game_name;
    if (!relative.ends_with(".json")) {
        relative += ".json";
    }
    return ReadExtended<ItemTable>(relative, ParseItemTable);
}

/**
 * Whether an index lies inside an array.
 */
template <typename Array>
bool Inside(const Array &array, int index) {
    return index >= 0 && static_cast<std::size_t>(index) < std::size(array);
}

/**
 * Fills common item records through the common cursor, as COMINIT and COM do.
 */
void Apply(const CommonTable &table) {
    CGameData &data = GameItemDataManage;
    if (table.count) {
        data.common_num = static_cast<u16>(*table.count);
        comdatapt_num = 0;
        comdatapt = data.common_data;
        std::memset(local_itemdatano_converttable, -1, sizeof(local_itemdatano_converttable));
    }
    for (const auto &source : table.records) {
        // Retail runs its cursor past its table; records past it are dropped.
        if (!Inside(local_com_itemdata, comdatapt_num)) {
            continue;
        }
        CDataCommon &record = local_com_itemdata[comdatapt_num];
        record.item_no = static_cast<s16>(source.item_no);
        record.type = static_cast<u8>(source.type);
        record.list_no = static_cast<s16>(source.list_no);
        record.active_set = static_cast<u8>(source.active_set);
        record.stack_num = static_cast<s16>(source.stack_num);
        record.max_num = static_cast<u16>(source.max_num);
        if (ConvertUsedItemType(record.type) == USED_ITEM_TYPE_WEAPON && record.max_num > 0x64) {
            record.max_num = 0x90;
        }
        record.icon_texture_no = static_cast<u8>(source.icon_texture_no);
        record.icon_no = static_cast<s16>(source.icon_no);
        record.message_no = static_cast<s16>(source.message_no);
        if (source.file_name) {
            std::memcpy(record.file_name, source.file_name->c_str(), source.file_name->size() + 1);
        }
        record.attribute = static_cast<u32>(source.attribute);
        record.name = nullptr;
        // Retail indexes the item-number lookup unchecked.
        if (Inside(local_itemdatano_converttable, record.item_no)) {
            local_itemdatano_converttable[record.item_no] = static_cast<short>(comdatapt_num);
        }
        comdatapt = &record + 1;
        ++comdatapt_num;
    }
}

/**
 * Stores integers into a short array.
 */
template <std::size_t N>
void CopyValues(s16 (&target)[N], const std::array<int, N> &source) {
    for (std::size_t index = 0; index < N; ++index) {
        target[index] = static_cast<s16>(source[index]);
    }
}

/**
 * Fills weapon records through the weapon cursor, as WEPNUM and the WEP rows do.
 */
void Apply(const CountedTable<WeaponRecord> &table) {
    CGameData &data = GameItemDataManage;
    data.weapon_num = static_cast<u16>(table.count);
    SpiWeaponPt = data.weapon_data;
    for (const auto &source : table.rows) {
        if (SpiWeaponPt == nullptr) {
            break;
        }
        CDataWeapon &weapon = *SpiWeaponPt;
        weapon.durability = static_cast<s16>(source.durability);
        weapon.levelup_exp = static_cast<s16>(source.levelup_exp);
        CopyValues(weapon.status, source.status);
        CopyValues(weapon.status_max, source.status_max);
        CopyValues(weapon.attribute, source.attribute);
        CopyValues(weapon.attribute_max, source.attribute_max);
        weapon.initial_fusion_point = static_cast<u8>(fptoui(source.initial_fusion_point));
        weapon.pallet_color = static_cast<u8>(source.pallet_color);
        weapon.unk_47 = static_cast<u8>(source.unk_47);
        weapon.fusion_point = static_cast<u8>(source.fusion_point);
        weapon.special = static_cast<u32>(source.special);
        weapon.attack_type = static_cast<u8>(source.attack_type.value_or(0));
        weapon.model_no = static_cast<u8>(source.model_no.value_or(0));
        CopyValues(weapon.buildup_weapon, source.buildup_weapon);
        if (source.buildup_monster) {
            CopyValues(weapon.buildup_monster, *source.buildup_monster);
        }
        // Retail advances the cursor past its table; it becomes null at the table's end.
        if (++SpiWeaponPt == std::end(local_weapondata)) {
            SpiWeaponPt = nullptr;
        }
    }
}

/**
 * Fills usable item records by item number, as ITEMINIT and ITEM do.
 */
void Apply(const CountedTable<UsableItemRecord> &table) {
    CGameData &data = GameItemDataManage;
    data.item_num = static_cast<u16>(table.count);
    SpiItemPt = data.item_data;
    for (const auto &source : table.rows) {
        SpiItemPt = GetItemInfoData(source.item_no);
        if (SpiItemPt == nullptr) {
            continue;
        }
        auto flags = static_cast<u32>(source.use_flags);
        if ((flags & ITEM_USE_FLAG_CURE_ALL) != 0) {
            flags = (flags & ~ITEM_USE_FLAG_CURE_ALL) | ITEM_USE_FLAG_CURE_STOP | ITEM_USE_FLAG_CURE_POISON | ITEM_USE_FLAG_CURE_CURSE |
                    ITEM_USE_FLAG_CURE_SLOW | ITEM_USE_FLAG_CURE_STONE | ITEM_USE_FLAG_CURE_DRY;
        }
        SpiItemPt->use_flags = flags;
        SpiItemPt->action_flags = static_cast<u32>(source.action_flags);
        SpiItemPt->target_flags = static_cast<u16>(source.target_flags);
        CopyValues(SpiItemPt->value, source.value);
    }
}

/**
 * Fills attachment records through the attachment cursor, as AT_INIT and the AT rows do.
 */
void Apply(const CountedTable<AttachmentRecord> &table) {
    CGameData &data = GameItemDataManage;
    data.attach_num = static_cast<u16>(table.count);
    SpiAttach = data.attach_data;
    for (const auto &source : table.rows) {
        if (SpiAttach == nullptr) {
            break;
        }
        CopyValues(SpiAttach->status, source.status);
        CopyValues(SpiAttach->attribute, source.attribute);
        SpiAttach->special = static_cast<u32>(source.special);
        // Retail advances the cursor past its table; it becomes null at the table's end.
        if (++SpiAttach == std::end(local_attachdata)) {
            SpiAttach = nullptr;
        }
    }
}

/**
 * Fills ridepod part records by item number, as ROBOINIT and RB_PARTS do.
 */
void Apply(const CountedTable<RidepodPartRecord> &table) {
    CGameData &data = GameItemDataManage;
    data.robo_num = static_cast<u16>(table.count);
    SpiRoboPart = data.robo_data;
    for (const auto &source : table.rows) {
        SpiRoboPart = data.GetRoboData(source.item_no);
        if (SpiRoboPart == nullptr) {
            continue;
        }
        CDataRoboPart &part = *SpiRoboPart;
        part.use_capacity = static_cast<s16>(source.use_capacity);
        part.offset_no = static_cast<u8>(source.offset_no);
        switch (source.type) {
            case 0:
                part.defence = static_cast<s16>(source.defence);
                break;
            case 1:
                part.durability = static_cast<s16>(source.durability);
                part.attack = static_cast<s16>(source.attack);
                part.durable = static_cast<s16>(source.durable);
                CopyValues(part.attribute, source.attribute);
                part.attack_type = static_cast<s16>(source.attack_type);
                break;
            case 2:
                part.unk_4 = static_cast<s16>(source.unk_4);
                part.move_type = static_cast<s16>(source.move_type);
                break;
            case 3:
                part.energy = static_cast<s16>(source.energy);
                break;
            default:
                break;
        }
        ++SpiRoboPart;
    }
}

/**
 * Fills fish records by item number, as FISHINIT and FISH do.
 */
void Apply(const CountedTable<FishRecord> &table) {
    CGameData &data = GameItemDataManage;
    data.fish_num = static_cast<u16>(table.count);
    SpiFish = data.fish_data;
    for (const auto &source : table.rows) {
        SpiFish = data.GetFishData(source.item_no);
        if (SpiFish == nullptr) {
            continue;
        }
        SpiFish->size = source.size;
        SpiFish->unk_4 = static_cast<s16>(source.unk_4);
        SpiFish->battle = static_cast<u16>(source.battle);
        SpiFish->boost = static_cast<u16>(source.boost);
        SpiFish->endurance = static_cast<u16>(source.endurance);
        SpiFish->tenacity = static_cast<u16>(source.tenacity);
        SpiFish->stamina = static_cast<u16>(source.stamina);
        if (source.unk_10) {
            SpiFish->unk_10 = static_cast<s16>(*source.unk_10);
        }
    }
}

/**
 * Fills guard values by item number, as GRDNUM and GRD do.
 */
void Apply(const CountedTable<GuardRecord> &table) {
    CGameData &data = GameItemDataManage;
    data.guard_num = static_cast<u16>(table.count);
    for (const auto &source : table.rows) {
        if (s16 *guard = data.GetGuardData(source.item_no)) {
            *guard = static_cast<s16>(source.value);
        }
    }
}

/**
 * Copies an item name into the message arena, converting font codes for the languages that use them.
 */
char *CopyItemName(std::optional<std::string> name, mgCMemory *memory) {
    if (LanguageCode >= 2 && LanguageCode < 6) {
        // ConvertFontCode only shortens text, so the source length bounds the result.
        std::vector<char> converted(std::max<std::size_t>(0x100, name ? name->size() + 1 : 0), '\0');
        if (name) {
            ConvertFontCode(name->data(), converted.data());
        }
        return mgCopyString(converted.data(), memory);
    }
    return mgCopyString(name ? name->data() : nullptr, memory);
}

} // namespace

int LoadGameDataAnalyze(char *name) {
    if (name == nullptr) {
        return 0;
    }
    SetCurrentDir(nullptr);
    const auto table = ReadItemTable("menu/cfg7/" + std::string(name));
    if (!table) {
        return 0;
    }
    std::visit([](const auto &contents) { Apply(contents); }, *table);
    return 1;
}

int CGameData::LoadItemSystemMes(int language) {
    // Cleared here on every language load: cursor rebinding elsewhere must keep live sound records.
    auto *root = ArenaRoot(&message_root, 0x280, "ItemMessages");
    std::memset(root, 0, 0x2800 * kArenaHeadroom);
    mgCMemory memory;
    memory.stSetBuffer(root, 0x280 * kArenaHeadroom);
    const auto path = "menu/cfg7/comdatmes" + std::to_string(language) + ".cfg.json";
    const auto relative = native_config::GamePath(path.c_str());
    if (auto messages = ReadExtended<ItemMessages>(relative.value_or(path), ParseMessages)) {
        for (auto &message : messages->messages) {
            if (CDataCommon *record = GameItemDataManage.GetCommonData(message.item_no)) {
                record->name = CopyItemName(std::move(message.name), &memory);
            }
        }
    }
    return 1;
}
