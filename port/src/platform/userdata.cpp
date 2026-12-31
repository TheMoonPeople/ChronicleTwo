#include "common.h"
#include "mw_runtime.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>

#include "gamedata.hpp"
#include "mainloop.hpp"
#include "memcard.hpp"
#include "memory/tracked_copy.hpp"
#include "menuchr.hpp"
#include "menucls1.hpp"
#include "menucommon.hpp"
#include "mods/host.hpp"
#include "monster.hpp"
#include "npccfg.hpp"
#include "pal_timing.hpp"
#include "quest.hpp"
#include "savedata.hpp"
#include "scene.hpp"
#include "scenesnd.hpp"
#include "text/bounded.hpp"
#include "userdata.hpp"

/**
 *
 * Packs a fish's inventory data into its password representation.
 *
 */
struct PackedFish {
    u16 item_no : 9;   /**< Inventory item number of the fish. */
    u8  sex : 1;       /**< Sex of the fish, a BREEDFISH_SEX. */
    u8  color : 5;     /**< Colour variant of the fish. */
    u8  battle : 7;    /**< Battle parameter. */
    u16 stamina : 7;   /**< Stamina parameter. */
    u16 length : 15;   /**< Fish length. */
    u16 weight : 15;   /**< Fish weight. */
    u8  boost : 7;     /**< Boost parameter. */
    u16 endurance : 7; /**< Endurance parameter. */
    u8  kind : 2;      /**< Fish variety used to select its displayed name. */
    u8  tenacity : 7;  /**< Tenacity parameter. */
    u16 flags : 8;     /**< Fish state flags. */
};

/**
 *
 * Views a packed fish as fields or as password bytes.
 *
 */
union PackedFishBuffer {
    signed char bytes[14]; /**< Bytes written to or read from the password. */
    PackedFish  fish;      /**< Fish fields carried by those bytes. */
};

/**
 *
 * Holds party-membership bits used when filtering character changes.
 *
 */
struct CharaBitTable {
    int bit[4]; /**< Party bit corresponding to each selectable character. */
};

/**
 *
 * Gives the combat parameters and script names for monster transformations.
 *
 */
static MOS_HENGE_PARAM mos_henge_param[57] = {
    {0,   8,   4,  {0, 0}, "sewer_rat_form",        {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {1,   22,  12, {0, 0}, "sewer_rat_form",        {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {2,   64,  24, {0, 0}, "sewer_rat_form",        {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {3,   96,  42, {0, 0}, "sewer_rat_form",        {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {8,   7,   3,  {0, 0}, "froggy_form",           {"\x93\xC5\x89tL", "\x93\xC5\x89tH", nullptr, nullptr}                                                                                          },
    {9,   23,  11, {0, 0}, "froggy_form",           {"\x93\xC5\x89tL", "\x93\xC5\x89tH", nullptr, nullptr}                                                                                          },
    {10,  60,  23, {0, 0}, "froggy_form",           {"\x93\xC5\x89tL", "\x93\xC5\x89tH", nullptr, nullptr}                                                                                          },
    {11,  95,  41, {0, 0}, "froggy_form",           {"\x93\xC5\x89tL", "\x93\xC5\x89tH", nullptr, nullptr}                                                                                          },
    {22,  60,  20, {0, 0}, "wolf_form",             {"fox_\x8F"
                                       "e\x92"
                                       "e",
                                       "\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                       "b\x83V\x83\x85",
                                       nullptr, nullptr}                                                                                                     },
    {23,  88,  39, {0, 0}, "wolf_form",             {"fox_\x8F"
                                       "e\x92"
                                       "e",
                                       "\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                       "b\x83V\x83\x85",
                                       nullptr, nullptr}                                                                                                     },
    {24,  8,   3,  {0, 0}, "balloon_form",          {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {25,  22,  10, {0, 0}, "balloon_form",          {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {26,  64,  21, {0, 0}, "balloon_form",          {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {27,  96,  39, {0, 0}, "balloon_form",          {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {44,  7,   3,  {0, 0}, "pixie_form",            {"\x89\xCE\x92"
                                      "e\x82k\x82R",
                                      "\x89\xCE\x92"
                                      "e\x82g",
                                      nullptr, nullptr}                                                                                                     },
    {45,  23,  10, {0, 0}, "pixie_form",            {"\x95\x97\x92"
                                        "e\x82k\x82Q",
                                        "\x95\x97\x92"
                                        "e\x82g",
                                        nullptr, nullptr}                                                                                                   },
    {46,  60,  21, {0, 0}, "pixie_form",            {"\x95X\x92"
                                        "e\x82k\x82Q",
                                        "\x95X\x92"
                                        "e\x82g",
                                        nullptr, nullptr}                                                                                                   },
    {47,  95,  39, {0, 0}, "pixie_form",            {"\x97\x8B\x92"
                                        "e\x82k\x82Q",
                                        "\x97\x8B\x92"
                                        "e\x82g",
                                        nullptr, nullptr}                                                                                                   },
    {52,  9,   4,  {0, 0}, "himarra_form",          {"\x83q\x83}\x81[\x83\x89\x89\xF1\x93]\x8DU\x8C\x82", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82k", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr}},
    {53,  23,  12, {0, 0}, "himarra_form",          {"\x83q\x83}\x81[\x83\x89\x89\xF1\x93]\x8DU\x8C\x82", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82k", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr}},
    {54,  65,  24, {0, 0}, "himarra_form",          {"\x83q\x83}\x81[\x83\x89\x89\xF1\x93]\x8DU\x8C\x82", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82k", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr}},
    {55,  99,  42, {0, 0}, "himarra_form",          {"\x83q\x83}\x81[\x83\x89\x89\xF1\x93]\x8DU\x8C\x82", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82k", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr}},
    {72,  7,   3,  {0, 0}, "spider_lady_form",      {"\x8E\xF4\x82\xA2\x92"
                                            "e\x82"
                                            "e",
                                            "\x8E\xF4\x82\xA2\x92"
                                            "e\x82k",
                                            "\x8E\xF4\x82\xA2\x92"
                                            "e\x82g",
                                            nullptr}                                                                                                  },
    {73,  23,  11, {0, 0}, "spider_lady_form",      {"\x8E\xF4\x82\xA2\x92"
                                              "e\x82"
                                              "e",
                                              "\x8E\xF4\x82\xA2\x92"
                                              "e\x82k",
                                              "\x8E\xF4\x82\xA2\x92"
                                              "e\x82g",
                                              nullptr}                                                                                                },
    {74,  60,  23, {0, 0}, "spider_lady_form",      {"\x8E\xF4\x82\xA2\x92"
                                              "e\x82"
                                              "e",
                                              "\x8E\xF4\x82\xA2\x92"
                                              "e\x82k",
                                              "\x8E\xF4\x82\xA2\x92"
                                              "e\x82g",
                                              nullptr}                                                                                                },
    {75,  95,  41, {0, 0}, "spider_lady_form",      {"\x8E\xF4\x82\xA2\x92"
                                              "e\x82"
                                              "e",
                                              "\x8E\xF4\x82\xA2\x92"
                                              "e\x82k",
                                              "\x8E\xF4\x82\xA2\x92"
                                              "e\x82g",
                                              nullptr}                                                                                                },
    {102, 59,  30, {0, 0}, "pumpkinhead_form",      {"\x82\xA9\x82\xDA\x82\xBF\x82\xE1\x94\x9A\x92"
                                               "e",
                                               "\x82l\x8F\xAC\x94\x9A\x94\xAD", nullptr, nullptr}                                                     },
    {103, 88,  50, {0, 0}, "pumpkinhead_form",      {"\x82\xA9\x82\xDA\x82\xBF\x82\xE1\x94\x9A\x92"
                                               "e",
                                               "\x82l\x8F\xAC\x94\x9A\x94\xAD", nullptr, nullptr}                                                     },
    {112, 80,  26, {0, 0}, "gemron_bullet_form",    {"\x89\xCE\x92"
                                                 "e\x82"
                                                 "e",
                                                 "\x89\xCE\x92"
                                                 "e\x82k\x82R",
                                                 nullptr, nullptr}                                                                                  },
    {116, 44,  22, {0, 0}, "gemron_bullet_form",    {"\x95X\x92"
                                                 "e\x82"
                                                 "e",
                                                 "\x95X\x92"
                                                 "e\x82k\x82Q",
                                                 "\x95X\x92"
                                                 "e\x82g",
                                                 nullptr}                                                                                           },
    {120, 55,  24, {0, 0}, "gemron_bullet_form",    {"\x97\x8B\x92"
                                                 "e\x82"
                                                 "e",
                                                 "\x97\x8B\x92"
                                                 "e\x82k\x82Q",
                                                 "\x97\x8B\x92"
                                                 "e\x82g",
                                                 nullptr}                                                                                           },
    {124, 33,  20, {0, 0}, "gemron_bullet_form",    {"\x95\x97\x92"
                                                 "e\x82"
                                                 "e",
                                                 "\x95\x97\x92"
                                                 "e\x82k\x82Q",
                                                 "\x95\x97\x92"
                                                 "e\x82g",
                                                 nullptr}                                                                                           },
    {128, 75,  28, {0, 0}, "gemron_bullet_form",    {"\x90\xB9\x92"
                                                 "e\x82"
                                                 "e",
                                                 "\x90\xB9\x92"
                                                 "e\x82k\x82Q",
                                                 "\x90\xB9\x92"
                                                 "e\x82g",
                                                 nullptr}                                                                                           },
    {136, 30,  12, {0, 0}, "ram_form",              {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {137, 70,  24, {0, 0}, "ram_form",              {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {139, 100, 34, {0, 0}, "ram_form",              {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {150, 60,  23, {0, 0}, "goyone_form",           {"\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82k\x82Q", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr, nullptr}                                       },
    {151, 95,  41, {0, 0}, "goyone_form",           {"\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82k\x82Q", "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr, nullptr}                                       },
    {154, 55,  30, {0, 0}, "gourgon_form",          {"\x90\xCE\x89\xBB\x92"
                                           "e\x82k",
                                           "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr, nullptr}                                                     },
    {155, 88,  42, {0, 0}, "gourgon_form",          {"\x90\xCE\x89\xBB\x92"
                                           "e\x82k",
                                           "\x82\xCB\x82\xCE\x82\xCB\x82\xCE\x82g", nullptr, nullptr}                                                     },
    {166, 65,  40, {0, 0}, "guardia_form",          {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {167, 85,  60, {0, 0}, "guardia_form",          {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {176, 7,   3,  {0, 0}, "skeleton_soldier_form", {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {177, 23,  11, {0, 0}, "skeleton_soldier_form", {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {180, 60,  23, {0, 0}, "skeleton_soldier_form", {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {183, 95,  41, {0, 0}, "skeleton_soldier_form", {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {186, 61,  25, {0, 0}, "skeleton_soldier_form", {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {187, 89,  38, {0, 0}, "skeleton_soldier_form", {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {220, 8,   3,  {0, 0}, "bomber_head_form",      {"\x83{\x83\x93\x83o\x83w\x8E\xA9\x94\x9A", nullptr, nullptr, nullptr}                                                                          },
    {221, 22,  10, {0, 0}, "bomber_head_form",      {"\x83{\x83\x93\x83o\x83w\x8E\xA9\x94\x9A", nullptr, nullptr, nullptr}                                                                          },
    {222, 64,  21, {0, 0}, "bomber_head_form",      {"\x83{\x83\x93\x83o\x83w\x8E\xA9\x94\x9A", nullptr, nullptr, nullptr}                                                                          },
    {223, 96,  39, {0, 0}, "bomber_head_form",      {"\x83{\x83\x93\x83o\x83w\x8E\xA9\x94\x9A", nullptr, nullptr, nullptr}                                                                          },
    {224, 36,  20, {0, 0}, "club_form",             {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {228, 57,  24, {0, 0}, "club_form",             {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {232, 66,  40, {0, 0}, "club_form",             {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {236, 45,  22, {0, 0}, "club_form",             {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
    {240, 80,  20, {0, 0}, "club_form",             {nullptr, nullptr, nullptr, nullptr}                                                                                                            },
};

/**
 *
 * Maps fish item numbers to the fishing record slots.
 *
 */
static short fish_record_dataindex_convert[19] = {320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 310, -1};

/**
 *
 * Gives the fish capacity of each aquarium tank.
 *
 */
s8 aquarium_fish_maxtbl[3] = {6, 4, 2};

/**
 *
 * Keeps the weapon to restore after the fishing game.
 *
 */
static CGameDataUsed *FishGamePreEquip;

/**
 *
 * Caches the time band used for battle parameters.
 *
 */
static int BattleParamater_TimeBand;

CUserDataManager *GetUserDataMan() {
    CSaveData *save = GetSaveData();
    return save != nullptr ? &save->user_data : nullptr;
}

CFishingTournament *GetFishTournament() {
    CUserDataManager *user = GetUserDataMan();
    return user != nullptr ? &user->fish_tournament : nullptr;
}

CFishAquarium *GetAquariumData() {
    CUserDataManager *user = GetUserDataMan();
    return user != nullptr ? &user->aquarium : nullptr;
}

int COMMON_GAGE::CheckFill() {
    int full = {};

    full = true;

    if (this->max != this->now) {
        full = false;
    }

    return full;
}

float COMMON_GAGE::GetRate() {
    if (this->max != 0.0f) {
        return this->now / this->max;
    }

    return 0.0f;
}

void COMMON_GAGE::SetFillRate(float rate) {
    this->now = this->max * rate;
}

void COMMON_GAGE::AddPoint(float amount) {
    float now = {};
    float max = {};

    now = (this->now + amount);
    this->now = now;

    if (now <= 0.0f) {
        this->now = 0.0f;
    }

    max = this->max;

    if (max <= this->now) {
        this->now = max;
    }
}

void COMMON_GAGE::AddRate(float rate) {
    float now = {};
    float max = {};

    this->now += this->max * rate;
    now = this->now;

    if (now <= 0.0f) {
        this->now = 0.0f;
    }

    max = this->max;

    if (max <= this->now) {
        this->now = max;
    }
}

float GetCommonGageRate(COMMON_GAGE *gage) {
    if (gage != nullptr) {
        return gage->GetRate();
    }

    return 0.0f;
}

int CalcBreedFishParam(BREEDFISH_USED *fish) {
    u16 *param = fish->param;
    int  total = 0;
    int  i = {};

    for (i = 0; i < BREEDFISH_STAT_COUNT; i++) {
        total += param[i];
    }

    return total;
}

void SetFishingGamePreEquip(CGameDataUsed *data) {
    FishGamePreEquip = data;
}

void ReEquipFishingGameWeapon() {
    if (FishGamePreEquip != nullptr) {
        CUserDataManager *manager = GetUserDataMan();
        manager->SetChrEquip(USER_CHARA_MAX, FishGamePreEquip);
        FishGamePreEquip = nullptr;
    }
}

int CheckFishingWeapon(CGameDataUsed *weapon) {
    return FishGamePreEquip == weapon;
}

void GameDataSwap(CGameDataUsed *first, CGameDataUsed *second, int mode) {

    int            first_is_rod = {};
    CGameDataUsed *equipped = {};

    if (first == nullptr || second == nullptr) {
        return;
    }

    {

        CGameDataUsed spare;
        spare.CopyGameData(first);
        first->CopyGameData(second);
        second->CopyGameData(&spare);

        if (mode == 1) {
            equipped = &GetUserDataMan()->chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE];

            if (equipped == first || equipped == second) {
                first_is_rod = first->IsFishingRod();

                if (first_is_rod != second->IsFishingRod()) {
                    if (equipped == first) {
                        SetFishingGamePreEquip(nullptr);

                        if (first->IsFishingRod()) {
                            SetFishingGamePreEquip(second);
                        }
                    }

                    if (equipped == second) {
                        SetFishingGamePreEquip(nullptr);

                        if (second->IsFishingRod()) {
                            SetFishingGamePreEquip(first);
                        }
                    }

                    return;
                }
            }

            if (equipped->IsFishingRod() &&
                (first == FishGamePreEquip || second == FishGamePreEquip)) {
                if (first == FishGamePreEquip) {
                    SetFishingGamePreEquip(second);
                    return;
                }

                if (second == FishGamePreEquip) {
                    SetFishingGamePreEquip(first);
                }
            }
        }
    }
}

int CheckNowRoboUseCapacity(ROBO_DATA *robo, int *out_capacity) {
    int used = 0;

    for (int i = 0; i < 4; i++) {
        used += robo->parts[i].GetUseCapacity();
    }

    if (out_capacity != nullptr) {
        *out_capacity = GetUserDataMan()->CheckCapacity();
    }

    return used;
}

CGameDataUsed::CGameDataUsed() {
    Init();
}

void CGameDataUsed::Init() {
    memset(this, 0, sizeof(CGameDataUsed));
}

int CGameDataUsed::CheckTypeEnableStack() {
    if (used_type == USED_ITEM_TYPE_ITEM) {
        return true;
    }

    if (used_type == USED_ITEM_TYPE_ATTACH) {
        if (item_no == ITEM_ID_SPECTOL) {
            return false;
        }

        return (item_no == ITEM_ID_MONSTER_DROP) ^ 1;
    }

    return false;
}

std::optional<std::string> CGameDataUsed::DataPath() const {
    return ItemFilePath(item_no, 0);
}

int CGameDataUsed::IsWhoEquip() {
    int item_type = {};

    if (this->used_type == USED_ITEM_TYPE_WEAPON) {
        item_type = this->item_type;

        if (item_type == ITEM_DATA_MAX_MELEE || item_type == ITEM_DATA_MAX_GUN || item_type == ITEM_DATA_MAX_CLOTHES || item_type == ITEM_DATA_MAX_HAT || item_type == ITEM_DATA_MAX_SHOES) {
            return USER_CHARA_MAX;
        }

        if (item_type == ITEM_DATA_MONICA_MELEE || item_type == ITEM_DATA_MONICA_MAGIC || item_type == ITEM_DATA_MONICA_CLOTHES || item_type == ITEM_DATA_MONICA_ACCESSORY || item_type == ITEM_DATA_MONICA_BOOTS) {
            return USER_CHARA_MONICA;
        }

        return -1;
    }

    if (this->used_type == USED_ITEM_TYPE_ROBO_PART) {
        return USER_CHARA_ROBO;
    }

    return -1;
}

int CGameDataUsed::GetLevel() {
    if (used_type == USED_ITEM_TYPE_WEAPON) {
        return data.weapon.level;
    }

    if (used_type == USED_ITEM_TYPE_ATTACH) {
        return this->data.attach.level;
    }

    return 0;
}

int CGameDataUsed::GetPalletColor() {
    CDataWeapon *data = {};

    switch (this->used_type) {
        case USED_ITEM_TYPE_WEAPON:
            data = GameItemDataManage.GetWeaponData(this->item_no);

            if (data != nullptr) {
                return static_cast<s8>(data->pallet_color);
            }

            return 0;
    }

    return 0;
}

int CGameDataUsed::GetSpectolNo() {
    if (item_no == ITEM_ID_SPECTOL) {
        return this->data.attach.spectol_item_no;
    }

    return 0;
}

int CGameDataUsed::CheckStackRemain() {
    CDataCommon *record = {};

    if (CheckTypeEnableStack() == 0) {
        return 0;
    }

    record = GetCommonItemData(this->item_no);

    if (record != nullptr) {
        return record->stack_num - GetNum();
    }

    return 0;
}

int CGameDataUsed::GetNum() {
    if (item_no <= 0) {
        return 0;
    }

    switch (used_type) {
        case USED_ITEM_TYPE_ITEM:
        case USED_ITEM_TYPE_COSTUME:
            return this->data.item.num;
        case USED_ITEM_TYPE_ATTACH:
            if (item_type == ITEM_DATA_SPECTOL) {
                return 1;
            }

            if (item_type == ITEM_DATA_MONSTER_DROP) {
                return 1;
            }

            return this->data.attach.num;
        default:
            return 1;
    }
}

int CGameDataUsed::GetActiveSetNum() {
    return this->IsActiveSet();
}

int CGameDataUsed::AddNum(int count, int clear) {
    int            num = {};
    CDataCommon   *record = {};
    CGameDataUsed *stacked = this;
    CGameDataUsed *attachment = this;

    if (item_no <= 0) {
        return 0;
    }

    record = GetCommonItemData(item_no);

    if (used_type != USED_ITEM_TYPE_ATTACH) {
        num = 1;

        if (used_type != USED_ITEM_TYPE_ITEM) {
            num += count;
        } else {
            stacked->data.item.num += count;

            if (stacked->data.item.num < 0) {
                stacked->data.item.num = 0;
            }

            if (record != nullptr && record->max_num < stacked->data.item.num) {
                stacked->data.item.num = record->max_num;
            }

            num = stacked->data.item.num;
        }
    } else {
        attachment->data.attach.num += count;

        if (attachment->data.attach.num < 0) {
            attachment->data.attach.num = 0;
        }

        if (record != nullptr && record->max_num < attachment->data.attach.num) {
            attachment->data.attach.num = record->max_num;
        }

        num = attachment->data.attach.num;
    }

    if (num <= 0) {
        if (clear != 0) {
            Init();
        }
    }

    return num;
}

int CGameDataUsed::GetUseCapacity() {
    CDataRoboPart *robo_data = GameItemDataManage.GetRoboData(item_no);

    if (robo_data != nullptr) {
        return robo_data->use_capacity;
    }

    return 0;
}

int CGameDataUsed::AddFishHp(int amount) {
    if (used_type == USED_ITEM_TYPE_FISH) {
        CGameDataUsed *fish = this;
        int            hp = fish->data.fish.hp + amount;

        if (hp < 0) {
            hp = 0;
        }

        if (hp > 100) {
            hp = 100;
        }

        fish->data.fish.hp = hp;
        return fish->data.fish.hp;
    }

    return 0;
}

int CGameDataUsed::IsActiveSet() {
    CDataCommon *item = GetCommonItemData(item_no);

    if (item != nullptr) {
        return item->active_set;
    }

    return false;
}

void CGameDataUsed::TransToPassword(char *data, int length) {
    CGameDataUsed   *item = this;
    PackedFishBuffer buffer{};
    signed char     *src = {};
    int              i = {};
    BREEDFISH_USED  *body = {};

    if (data != nullptr) {
        memset(data, 0, 4);

        switch (used_type) {
            case USED_ITEM_TYPE_FISH: {
                body = &item->data.fish;
                memset(&buffer, 0, sizeof(buffer.bytes));
                buffer.fish.item_no = item->item_no;
                buffer.fish.sex = body->sex;
                buffer.fish.color = body->color;
                buffer.fish.battle = body->param[BREEDFISH_STAT_BATTLE];
                buffer.fish.stamina = body->param[BREEDFISH_STAT_STAMINA];
                buffer.fish.length = body->size;
                buffer.fish.weight = body->weight;
                buffer.fish.boost = body->param[BREEDFISH_STAT_BOOST];
                buffer.fish.endurance = body->param[BREEDFISH_STAT_ENDURANCE];
                buffer.fish.kind = body->kind;
                buffer.fish.tenacity = body->param[BREEDFISH_STAT_TENACITY];
                buffer.fish.flags = body->flags;
                src = buffer.bytes;

                for (i = 0; i < length && i < 14; i++) {
                    data[i] = src[i];
                }

                data[i] = 0;
            }
        }
    }
}

void CGameDataUsed::TransToData(char *data, int length) {
    CGameDataUsed   *item = this;
    PackedFishBuffer buffer{};
    signed char     *dst = {};
    int              i = {};

    if (data != nullptr) {
        switch (used_type) {
            case USED_ITEM_TYPE_FISH: {
                dst = buffer.bytes;

                for (i = 0; i < 14 && i < length; i++) {
                    dst[i] = data[i];
                }

                item->item_no = buffer.fish.item_no;
                item->data.fish.sex = buffer.fish.sex;
                item->data.fish.color = buffer.fish.color;
                item->data.fish.param[BREEDFISH_STAT_BATTLE] = buffer.fish.battle;
                item->data.fish.param[BREEDFISH_STAT_STAMINA] = buffer.fish.stamina;
                item->data.fish.size = buffer.fish.length;
                item->data.fish.weight = buffer.fish.weight;
                item->data.fish.param[BREEDFISH_STAT_BOOST] = buffer.fish.boost;
                item->data.fish.param[BREEDFISH_STAT_ENDURANCE] = buffer.fish.endurance;
                item->data.fish.param[BREEDFISH_STAT_TENACITY] = buffer.fish.tenacity;
                item->data.fish.kind = buffer.fish.kind;
                item->data.fish.flags = buffer.fish.flags;
            }
        }
    }
}

int CGameDataUsed::DeleteNum(int count) {
    int before = {};
    int delta = {};

    if (count <= 0) {
        return 0;
    }

    before = GetNum();

    switch (this->used_type) {
        case USED_ITEM_TYPE_ITEM:
        case USED_ITEM_TYPE_ATTACH:
            delta = AddNum(-count, 1);
            break;
        default:
            delta = 0;
            Init();
            break;
    }

    return before - delta;
}

int CGameDataUsed::RemainFusion() {
    if (used_type == USED_ITEM_TYPE_WEAPON) {
        return this->data.weapon.fusion_point;
    }

    return 0;
}

int CGameDataUsed::AddFusionPoint(int points) {
    int            total = {};
    CGameDataUsed *weapon = this;

    if (used_type == USED_ITEM_TYPE_WEAPON) {
        total = weapon->data.weapon.fusion_point + points;

        if (total < 0) {
            total = 0;
        }

        if (weapon->IsFishingRod()) {
            if (total >= 9999) {
                total = 9999;
            }
        } else if (total >= 999) {
            total = 999;
        }

        weapon->data.weapon.fusion_point = total;
        return weapon->data.weapon.fusion_point;
    }

    return 0;
}

int CGameDataUsed::GetEffectReadType(char **effect, char **sound, int *power) {
    // Gives the primary and secondary effect scripts for each weapon element.
    static char *magic_str[8] = {
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x89\xCE",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x89\xCE\x83q\x83"
        "b\x83g",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x95X",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x95X\x83q\x83"
        "b\x83g",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x97\x8B",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x97\x8B\x83q\x83"
        "b\x83g",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x95\x97",
        "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x95\x97\x83q\x83"
        "b\x83g",
    };

    int elem = {};

    if (used_type == USED_ITEM_TYPE_WEAPON) {
        int weapon_type = item_type;
        GetWeaponInfoData(item_no);

        if (weapon_type == ITEM_DATA_MONICA_MAGIC) {
            elem = this->GetActiveElem();

            if (effect != nullptr) {
                *effect = magic_str[elem * 2];
            }

            if (sound != nullptr) {
                *sound = magic_str[elem * 2 + 1];
            }

            if (power != nullptr) {
                *power = data.weapon.attribute[elem];
            }

            return elem;
        }
    }

    return 0;
}

float CGameDataUsed::GetWHp(int *hp) {
    float        rate = {};
    COMMON_GAGE *gauge = {};

    rate = 1.0f;
    gauge = nullptr;

    if (hp != nullptr) {
        hp[0] = 0;
        hp[1] = 0;
    }

    switch (used_type) {
        case USED_ITEM_TYPE_WEAPON:
            gauge = &data.weapon.whp;
            break;
        case USED_ITEM_TYPE_ROBO_PART:
            if (item_type == ITEM_DATA_ROBO_ARM) {
                gauge = &data.robopart.whp;
            }

            if (item_type == ITEM_DATA_ROBO_ENERGY_PACK) {
                gauge = &data.robopart.energy;
            }

            break;
    }

    if (gauge != nullptr) {
        if (hp != nullptr) {
            hp[0] = GetDispVolumeForFloat(gauge->now);
            hp[1] = static_cast<int>(gauge->max);
        }

        rate = gauge->GetRate();
    }

    return rate;
}

int CGameDataUsed::IsRepair() {
    switch (this->used_type) {
        case USED_ITEM_TYPE_WEAPON:
            if (static_cast<float>(GetDispVolumeForFloat(this->data.weapon.whp.now)) < this->data.weapon.whp.max) {
                return true;
            }

            break;
        case USED_ITEM_TYPE_ROBO_PART:
            if (this->item_type == ITEM_DATA_ROBO_ARM &&
                static_cast<float>(GetDispVolumeForFloat(this->data.robopart.whp.now)) < this->data.robopart.whp.max) {
                return true;
            }

            if (this->item_type == ITEM_DATA_ROBO_ENERGY_PACK &&
                static_cast<float>(GetDispVolumeForFloat(this->data.robopart.energy.now)) < this->data.robopart.energy.max) {
                return true;
            }

            break;
    }

    return false;
}

int CGameDataUsed::Repair(int points) {
    COMMON_GAGE *gauge = {};

    gauge = nullptr;

    switch (this->used_type) {
        case USED_ITEM_TYPE_WEAPON:
            gauge = &this->data.weapon.whp;
            break;
        case USED_ITEM_TYPE_ROBO_PART:
            if (this->item_type == ITEM_DATA_ROBO_ARM) {
                gauge = &this->data.robopart.whp;
            }

            if (this->item_type == ITEM_DATA_ROBO_ENERGY_PACK) {
                gauge = &this->data.robopart.energy;
            }

            break;
    }

    if (gauge != nullptr) {
        gauge->AddPoint(static_cast<float>(points));
    }

    return true;
}

int CGameDataUsed::GetEnableRepairItemNo() {
    if (item_type == ITEM_DATA_MAX_MELEE || item_type == ITEM_DATA_MONICA_MELEE || item_type == ITEM_DATA_ROBO_ARM) {
        return ITEM_ID_MELEE_REPAIR;
    }

    if (item_type == ITEM_DATA_MAX_GUN) {
        return ITEM_ID_GUN_REPAIR;
    }

    if (item_type == ITEM_DATA_MONICA_MAGIC) {
        return ITEM_ID_MAGIC_REPAIR;
    }

    if (item_type == ITEM_DATA_ROBO_ENERGY_PACK) {
        return ITEM_ID_RIDEPOD_FUEL;
    }

    return 0;
}

int CGameDataUsed::IsEnableUseRepair(int item_no) {
    return item_no == GetEnableRepairItemNo();
}

int CGameDataUsed::GetRoboInfoType() {
    CDataRoboPart *info = GetRoboPartInfoData(item_no);

    if (info == nullptr) {
        return -1;
    }

    if (item_type == ITEM_DATA_ROBO_ARM) {
        return info->attack_type;
    }

    if (item_type == ITEM_DATA_ROBO_LEG) {
        return info->move_type;
    }

    return -1;
}

std::optional<std::string> CGameDataUsed::RoboJointName() {
    CDataRoboPart *record = GetRoboPartInfoData(item_no);
    if (record == nullptr) {
        return std::nullopt;
    }
    if (item_type == ITEM_DATA_ROBO_ARM) {
        return std::format("body{}", record->GetOffsetNo());
    }
    if (item_type == ITEM_DATA_ROBO_BODY) {
        return std::format("arm{}", record->GetOffsetNo());
    }
    return std::nullopt;
}

std::optional<std::string> CGameDataUsed::RoboSoundFileName() {
    CDataRoboPart *record = GetRoboPartInfoData(item_no);
    if (record == nullptr || item_type != ITEM_DATA_ROBO_ARM) {
        return std::nullopt;
    }
    const long long offset_sound = static_cast<long long>(record->GetOffsetNo()) + 0x27;
    const int       sound_no = offset_sound < 0x28 || offset_sound > 0x32 ? 0x28 : static_cast<int>(offset_sound);
    return std::format("CH_0{}", sound_no);
}

int CGameDataUsed::IsBroken() {
    int hp[2];

    if (item_type == ITEM_DATA_ROBO_ENERGY_PACK) {
        GetWHp(hp);

        if (hp[0] <= 0) {
            return true;
        }
    }

    return false;
}

int CGameDataUsed::IsLevelUp() {

    switch (this->used_type) {
        case USED_ITEM_TYPE_WEAPON:
            if (this->data.weapon.level < 99) {
                if (this->data.weapon.abs.max <= static_cast<float>(GetDispVolumeForFloat(this->data.weapon.abs.now))) {
                    return true;
                }
            }

            break;
    }

    return false;
}

void CGameDataUsed::LevelUp() {
    // Gives a weapon's random durability gain when it levels up.
    static signed char htbl[10] = {1, 1, 1, 1, 1, 2, 2, 2, 3, 3};

    CUserDataManager *manager = GetUserDataMan();
    CDataWeapon      *info = GetWeaponInfoData(item_no);
    int               party_chara = {};
    WEAPON_USED      *block = {};
    float             rate = {};
    float             new_point = {};
    int               favoured = {};
    int               found = {};
    int               tries = {};
    int               slot = {};
    int               i = {};

    if (manager == nullptr || info == nullptr) {
        return;
    }

    {
        party_chara = manager->NowPartyCharaID();
        block = &data.weapon;
        rate = block->whp.GetRate();
        block->whp.max += static_cast<float>(htbl[GetRandI(10)]);

        if (255.0f <= block->whp.max) {
            block->whp.max = 255.0f;
        }

        new_point = block->whp.max * rate;

        if (new_point > block->whp.now) {
            block->whp.now = new_point;
        }

        if (block->level < 5) {
            if (block->status[WEAPON_STAT_ATTACK] < 100) {
                block->status[WEAPON_STAT_ATTACK] = block->status[WEAPON_STAT_ATTACK] + 2;
            } else {
                block->status[WEAPON_STAT_ATTACK] = block->status[WEAPON_STAT_ATTACK] + 3;
            }
        } else {
            block->status[WEAPON_STAT_ATTACK] = block->status[WEAPON_STAT_ATTACK] + 1;
        }

        block->status[WEAPON_STAT_DURABILITY] = block->status[WEAPON_STAT_DURABILITY] + 1;
        block->abs.now = 0.0f;
        block->abs.max =
            static_cast<float>(info->levelup_exp + info->levelup_exp / 2 * block->level);
        AddFusionPoint(info->fusion_point);
        favoured = false;

        if (party_chara == 1) {
            if (item_type == ITEM_DATA_MAX_MELEE) {
                favoured = true;
            }
        }

        if (party_chara == 0xF) {
            if (item_type == ITEM_DATA_MONICA_MELEE) {
                favoured = true;
            }
        }

        if (party_chara == 0x10) {
            if (item_type == ITEM_DATA_MAX_GUN) {
                favoured = true;
            }
        }

        if (party_chara == 0x1A) {
            if (item_type == ITEM_DATA_MONICA_MAGIC) {
                favoured = true;
            }
        }

        if (favoured == 1) {
            AddFusionPoint(1);
            CheckParamLimmit();
            found = false;
            tries = 0;

            do {
                slot = GetRandI(0x11) % 8;

                if (block->attribute[slot] < info->attribute_max[slot]) {
                    found = true;
                    block->attribute[slot] = block->attribute[slot] + 1;
                }

                tries++;
            } while (tries < 0x80 && found == 0);

            if (found <= 0 && tries >= 0x80) {
                for (i = 0; i < 8; i++) {
                    if (block->attribute[i] < info->attribute_max[i]) {
                        block->attribute[i] = block->attribute[i] + 1;
                        break;
                    }
                }
            }
        }

        block->level = block->level + 1;

        if (block->level > 99) {
            block->level = 99;
        }

        CheckParamLimmit();
    }
}

int CGameDataUsed::IsTrush() {
    int          is_rubbish = false;
    CDataCommon *item = GetCommonItemData(item_no);

    if (item != nullptr && (item->attribute & ITEM_ATTRIBUTE_TRUSH)) {
        is_rubbish = true;
    }

    if (used_type == USED_ITEM_TYPE_FISH) {
        if (data.fish.flags & BREEDFISH_FLAG_ELECTRIC) {
            is_rubbish = false;
        }
    }

    return is_rubbish;
}

int CGameDataUsed::IsSpectolTrans() {
    CDataCommon *record = GetCommonItemData(item_no);

    if (record != nullptr && (record->attribute & ITEM_ATTRIBUTE_SPECTOL_TRANS)) {
        return true;
    }

    return false;
}

void CGameDataUsed::ToSpectolTrans(CGameDataUsed *attach, int num) {
    int   count = {};
    char *name = {};
    int   level = {};
    int   bonus = {};

    if (attach != nullptr) {
        attach->Init();
        count = GetNum();

        if (0 < num) {
            count = num;
        }

        ATTACH_USED *spectol = &attach->data.attach;
        spectol->spectol_item_no = item_no;
        name = GetName(ITEM_NAME_TYPE_PLAIN);
        level = GetLevel();

        switch (used_type) {
            case USED_ITEM_TYPE_WEAPON: {
                WEAPON_USED *weapon = &data.weapon;

                if (level < 5) {
                    spectol->spectol_type = SPECTOL_TYPE_WEAPON_LOW;
                    spectol->spectol_value = GetRandI(4) + 1;
                    bonus = GetRandI(4) + 1;
                    int slot = GetRandI(10);

                    if (slot < 8) {
                        spectol->attribute[slot] = bonus;
                    } else {
                        spectol->status[slot - 8] = bonus;
                    }

                    spectol->special = 0;
                } else {
                    spectol->spectol_type = SPECTOL_TYPE_WEAPON;
                    spectol->spectol_value = weapon->level;

                    if (spectol->spectol_value > 20) {
                        spectol->spectol_value = 20;
                    }

                    spectol->special = weapon->special;
                    spectol->level = weapon->level;
                    spectol->status[WEAPON_STAT_ATTACK] = weapon->status[WEAPON_STAT_ATTACK];
                    spectol->status[WEAPON_STAT_DURABILITY] = fptosi(0.6f * weapon->status[WEAPON_STAT_DURABILITY]);
                    spectol->attribute[0] = fptosi(0.6f * weapon->attribute[0]);
                    spectol->attribute[1] = fptosi(0.6f * weapon->attribute[1]);
                    spectol->attribute[2] = fptosi(0.6f * weapon->attribute[2]);
                    spectol->attribute[3] = fptosi(0.6f * weapon->attribute[3]);
                    spectol->attribute[4] = fptosi(0.6f * weapon->attribute[4]);
                    spectol->attribute[5] = fptosi(0.6f * weapon->attribute[5]);
                    spectol->attribute[6] = fptosi(0.6f * weapon->attribute[6]);
                    spectol->attribute[7] = fptosi(0.6f * weapon->attribute[7]);
                }

                break;
            }
            case USED_ITEM_TYPE_ATTACH: {
                spectol->level = 0;
                ATTACH_USED *source = &data.attach;
                spectol->status[WEAPON_STAT_ATTACK] = source->status[WEAPON_STAT_ATTACK] * count;
                spectol->status[WEAPON_STAT_DURABILITY] = source->status[WEAPON_STAT_DURABILITY] * count;
                spectol->attribute[0] = source->attribute[0] * count;
                spectol->attribute[1] = source->attribute[1] * count;
                spectol->attribute[2] = source->attribute[2] * count;
                spectol->attribute[3] = source->attribute[3] * count;
                spectol->attribute[4] = source->attribute[4] * count;
                spectol->attribute[5] = source->attribute[5] * count;
                spectol->attribute[6] = source->attribute[6] * count;
                spectol->attribute[7] = source->attribute[7] * count;
                spectol->special = source->special;
                spectol->spectol_type = SPECTOL_TYPE_ATTACH;
                spectol->spectol_value = count;

                if (item_no == ITEM_ID_MONSTER_DROP) {
                    spectol->spectol_value = source->spectol_value;
                }

                break;
            }
            case USED_ITEM_TYPE_FISH:
                spectol->level = 0;
                spectol->attribute[7] = 2;
                spectol->special = 0;
                spectol->spectol_type = SPECTOL_TYPE_ITEM;
                spectol->spectol_value = 1;
                break;
            default:
                SetItemSpectolPoint(spectol->spectol_item_no, spectol, count);
                spectol->special = 0;
                spectol->spectol_type = SPECTOL_TYPE_ITEM;
                spectol->spectol_value = count;
                break;
        }

        spectol->level = level;
        attach->item_type = GameItemDataManage.GetDataType(ITEM_ID_SPECTOL);
        attach->used_type = USED_ITEM_TYPE_ATTACH;
        attach->item_no = ITEM_ID_SPECTOL;
        spectol->num = 1;
        attach->SetName(name);
        attach->CheckParamLimmit();
    }
}

void CGameDataUsed::GetStatusParam(short *param) {
    if (param != nullptr) {
        if (used_type == USED_ITEM_TYPE_WEAPON) {
            param[0] = data.weapon.status[WEAPON_STAT_ATTACK];
            param[1] = data.weapon.status[WEAPON_STAT_DURABILITY];
            param[2] = data.weapon.attribute[0];
            param[3] = data.weapon.attribute[1];
            param[4] = data.weapon.attribute[2];
            param[5] = data.weapon.attribute[3];
            param[6] = data.weapon.attribute[4];
            param[7] = data.weapon.attribute[5];
            param[8] = data.weapon.attribute[6];
            param[9] = data.weapon.attribute[7];
        } else if (used_type == USED_ITEM_TYPE_ATTACH) {
            CGameDataUsed *attachment = this;
            param[0] = attachment->data.attach.status[WEAPON_STAT_ATTACK];
            param[1] = attachment->data.attach.status[WEAPON_STAT_DURABILITY];
            param[2] = attachment->data.attach.attribute[0];
            param[3] = attachment->data.attach.attribute[1];
            param[4] = attachment->data.attach.attribute[2];
            param[5] = attachment->data.attach.attribute[3];
            param[6] = attachment->data.attach.attribute[4];
            param[7] = attachment->data.attach.attribute[5];
            param[8] = attachment->data.attach.attribute[6];
            param[9] = attachment->data.attach.attribute[7];
        } else if (used_type == USED_ITEM_TYPE_ROBO_PART) {

            param[0] = data.robopart.status[WEAPON_STAT_ATTACK];
            param[1] = data.robopart.status[WEAPON_STAT_DURABILITY];
            param[2] = data.robopart.status[2];
            param[3] = data.robopart.status[3];
            param[4] = data.robopart.status[4];
            param[5] = data.robopart.status[5];
            param[6] = data.robopart.status[6];
            param[7] = data.robopart.status[7];
            param[8] = data.robopart.status[8];
            param[9] = data.robopart.status[9];
        }
    }
}

void CGameDataUsed::GetStatusParam(short *param, float time) {
    this->GetStatusParam(param);

    if (this->item_no == ITEM_ID_LAMBS_SWORD) {
        if (GetTimeBand(time) == MAP_TIME_BAND_NIGHT) {
            *param = *param + (*param >> 1);
        } else {
            *param = *param >> 1;
        }
    }
}

int CGameDataUsed::IsBuildUp(int *count, int *item_nos, int *flags) {
    WEAPON_USED *weapon = {};
    CDataWeapon *info = {};
    CDataWeapon *target = {};
    float        mine[16];
    float        other[16];
    int          built_up = {};
    int          found = {};
    int          i = {};
    int          k = {};
    int          ok = {};

    built_up = 0;
    found = 0;

    if (this->used_type == USED_ITEM_TYPE_WEAPON) {
        weapon = &this->data.weapon;
        info = GetWeaponInfoData(this->item_no);

        if (info == nullptr) {
            return false;
        }

        mine[0] = weapon->status[WEAPON_STAT_ATTACK];
        mine[1] = weapon->attribute[0];
        mine[2] = weapon->attribute[1];
        mine[3] = weapon->attribute[2];
        mine[4] = weapon->attribute[3];
        mine[5] = weapon->attribute[4];
        mine[6] = weapon->attribute[5];
        mine[7] = weapon->attribute[6];
        mine[8] = weapon->attribute[7];

        for (i = 0; i < 3; i++) {
            target = GetWeaponInfoData(info->buildup_weapon[i]);

            if (target != nullptr) {
                other[0] = target->status[WEAPON_STAT_ATTACK];
                other[1] = target->attribute[0];
                other[2] = target->attribute[1];
                other[3] = target->attribute[2];
                other[4] = target->attribute[3];
                other[5] = target->attribute[4];
                other[6] = target->attribute[5];
                other[7] = target->attribute[6];
                other[8] = target->attribute[7];
                ok = true;

                for (k = 0; k < 9; k++) {
                    other[k] *= 0.9f;

                    if (mine[k] < other[k]) {
                        ok = false;
                        break;
                    }
                }

                found++;

                if (item_nos != nullptr) {
                    item_nos[i] = info->buildup_weapon[i];
                }

                if (flags != nullptr) {
                    flags[i] = ok;
                }

                if (ok != 0) {
                    built_up++;
                }
            }
        }
    }

    if (count != nullptr) {
        *count = found;
    }

    return built_up;
}

int CGameDataUsed::IsFishingRod() {
    if (this->item_no == ITEM_ID_FISHING_ROD || this->item_no == ITEM_ID_LURE_ROD) {
        return true;
    }

    return false;
}

int CGameDataUsed::GetActiveElem() {
    CGameDataUsed *weapon = this;
    int            best = {};
    int            i = {};

    if (this->used_type == USED_ITEM_TYPE_WEAPON) {
        best = 0;

        for (i = 1; i < 4; i++) {
            if (weapon->data.weapon.attribute[best] < weapon->data.weapon.attribute[i]) {
                best = i;
            }
        }

        return best;
    }

    return -1;
}

int CGameDataUsed::GetAttackType() {
    CDataWeapon *info = {};

    if (this->used_type == USED_ITEM_TYPE_WEAPON) {
        info = GetWeaponInfoData(this->item_no);

        if (info != nullptr) {
            return static_cast<s8>(info->attack_type);
        }
    }

    return this->used_type == USED_ITEM_TYPE_ROBO_PART ? this->GetRoboInfoType() : -1;
}

int CGameDataUsed::GetModelNo() {
    if (used_type == USED_ITEM_TYPE_WEAPON) {
        CDataWeapon *weapon = GetWeaponInfoData(item_no);

        if (weapon != nullptr) {
            return static_cast<signed char>(weapon->model_no);
        }

        return -1;
    }

    return -1;
}

std::optional<std::string> MainCharaModelName(int character_index, int alternate) {
    if (character_index != USER_CHARA_MAX && character_index != USER_CHARA_MONICA) {
        return std::nullopt;
    }
    CUserDataManager *user_data = GetUserDataMan();
    if (user_data == nullptr) {
        return std::nullopt;
    }
    CHARA_DATA *character_data = user_data->GetCharaDataPtr(character_index);
    if (character_data == nullptr) {
        return std::nullopt;
    }

    int model_number = std::clamp(character_data->equip[CHARA_EQUIP_MELEE].GetModelNo(), 0, 3);
    if (character_index == USER_CHARA_MAX) {
        model_number += 2;
    }
    const char *prefix = character_index == USER_CHARA_MAX ? "c01_base" : "c02_base";
    if (alternate != 0) {
        return std::format("{}.gltf", prefix);
    }
    return std::format("{}{}.gltf", prefix, model_number);
}

void CGameDataUsed::CheckParamLimmit() {
    if (used_type == USED_ITEM_TYPE_WEAPON) {
        CDataWeapon *weapon_info = GetWeaponInfoData(item_no);

        if (weapon_info == nullptr) {
            return;
        }

        WEAPON_USED *weapon = &data.weapon;

        if (255.0f <= weapon->whp.max) {
            weapon->whp.max = 255.0f;
        }

        if (weapon_info->status_max[WEAPON_STAT_ATTACK] < weapon->status[WEAPON_STAT_ATTACK]) {
            weapon->status[WEAPON_STAT_ATTACK] = weapon_info->status_max[WEAPON_STAT_ATTACK];
        }

        if (weapon_info->status_max[WEAPON_STAT_DURABILITY] < weapon->status[WEAPON_STAT_DURABILITY]) {
            weapon->status[WEAPON_STAT_DURABILITY] = weapon_info->status_max[WEAPON_STAT_DURABILITY];
        }

        for (int i = 0; i < 8; i++) {
            if (weapon_info->attribute_max[i] < weapon->attribute[i]) {
                weapon->attribute[i] = weapon_info->attribute_max[i];
            }

            if (weapon->attribute[i] < 0) {
                weapon->attribute[i] = 0;
            }
        }

        AddFusionPoint(0);

        if (99999.0f <= weapon->abs.max) {
            weapon->abs.max = 99999.0f;
        }

        if (weapon->abs.max < weapon->abs.now) {
            LevelUp();
        }
    }

    if (used_type == USED_ITEM_TYPE_ATTACH) {
        ATTACH_USED *attach = &data.attach;

        if (attach->status[WEAPON_STAT_ATTACK] > 999) {
            attach->status[WEAPON_STAT_ATTACK] = 999;
        }

        if (attach->status[WEAPON_STAT_DURABILITY] > 999) {
            attach->status[WEAPON_STAT_DURABILITY] = 999;
        }

        for (int i = 0; i < 8; i++) {
            if (attach->attribute[i] >= 999) {
                attach->attribute[i] = 999;
            }
        }
    }

    if (used_type == USED_ITEM_TYPE_FISH) {
        BREEDFISH_USED *fish = &data.fish;
        int             excess = CalcBreedFishParam(fish) - 400;
        u16            *param[BREEDFISH_STAT_COUNT] = {
            &fish->param[BREEDFISH_STAT_BOOST],
            &fish->param[BREEDFISH_STAT_ENDURANCE],
            &fish->param[BREEDFISH_STAT_TENACITY],
            &fish->param[BREEDFISH_STAT_STAMINA],
            &fish->param[BREEDFISH_STAT_BATTLE],
        };

        for (int i = 0; i < BREEDFISH_STAT_COUNT; i++) {
            if (*param[i] > 500) {
                param[i] = nullptr;
            }
        }

        while (excess > 0) {
            u16 *target = param[GetRandI(BREEDFISH_STAT_COUNT)];

            if (0 < *target) {
                excess--;
                (*target)--;
            }
        }

        int pass = 0;

        while (true) {
            bool stable = true;

            for (int i = 0; i < BREEDFISH_STAT_COUNT; i++) {
                while (*param[i] >= 101) {
                    u16 *lowest = param[0];
                    stable = false;

                    for (int k = 0; k < BREEDFISH_STAT_COUNT; k++) {
                        if (lowest != param[i]) {
                            if (*param[k] < *lowest) {
                                lowest = param[k];
                            }
                        }
                    }

                    if (lowest != nullptr) {
                        (*lowest)++;
                    }

                    (*param[i])--;
                }
            }

            if (!stable && pass < 4) {
                pass++;
            } else {
                break;
            }
        }
    }
}

void CGameDataUsed::TimeCheck(int elapsed) {
    int time_left = {};

    if (used_type == USED_ITEM_TYPE_FISH) {
        CGameDataUsed *fish = this;
        time_left = (fish->data.fish.timer - elapsed);

        if (time_left < 0) {
            time_left = 0;
        }

        fish->data.fish.timer = static_cast<u16>(time_left);
    }
}

int CGameDataUsed::GetGiftBoxItemNum() {
    int count = 0;

    if (used_type == USED_ITEM_TYPE_GIFT_BOX) {
        for (int i = 0; i < 3; i++) {
            if (this->data.giftbox.item_no[i] > 0) {
                count++;
            }
        }
    }

    return count;
}

int CGameDataUsed::SetGiftBoxItem(int item_no, int slot) {
    CGameDataUsed *box = this;
    int            result = {};
    int            i = {};

    result = -1;

    if (this->used_type == USED_ITEM_TYPE_GIFT_BOX) {
        if (slot < 0) {
            for (i = 0; i < 3; i++) {
                if (box->data.giftbox.item_no[i] <= 0) {
                    result = i;
                    box->data.giftbox.item_no[i] = item_no;
                    break;
                }
            }
        } else {
            box->data.giftbox.item_no[slot] = item_no;
        }
    }

    return result;
}

int CGameDataUsed::GetGiftBoxItemNo(int slot) {
    if (used_type == USED_ITEM_TYPE_GIFT_BOX) {
        if (0 <= slot && slot < 3) {
            return data.giftbox.item_no[slot];
        }
    }

    return 0;
}

int CGameDataUsed::GetGiftBoxSameItemNum(int box_item_no) {
    if (used_type != USED_ITEM_TYPE_GIFT_BOX) {
        return 0;
    }

    int count = 0;

    for (int i = 0; i < 3; i++) {
        if (this->data.giftbox.item_no[i] == box_item_no) {
            count++;
        }
    }

    return count;
}

void CGameDataUsed::CopyGameData(CGameDataUsed *other) {
    ROBO_DATA *robo = {};
    int        old_max = {};

    if (other != nullptr) {
        dc2::memory::CopyTrackedBytes(this, other, sizeof(CGameDataUsed));
        robo = &GetUserDataMan()->robo_data;

        if (robo != nullptr && &robo->parts[ROBO_PART_PACK] == this) {
            old_max = fptosi(robo->hp.max);
            robo->hp.max = this->data.robopart.energy.max;

            if (static_cast<float>(old_max) <= 0.0f) {
                robo->hp.now = robo->hp.max;
            }

            if (robo->hp.max < robo->hp.now) {
                robo->hp.now = robo->hp.max;
            }
        }
    }
}

int CGameDataUsed::CopyDataWeapon(int item_no) {
    CDataWeapon *record = {};
    char        *message = {};
    float        durability = {};
    WEAPON_USED *weapon = {};

    record = GameItemDataManage.GetWeaponData(item_no);

    if (record == nullptr) {
        return false;
    }

    this->used_type = USED_ITEM_TYPE_WEAPON;
    this->item_no = item_no;
    this->item_type = GetItemDataType(item_no);
    weapon = &this->data.weapon;
    this->data.weapon.level = 0;
    durability = record->durability;
    this->data.weapon.whp.max = durability;
    this->data.weapon.whp.now = durability;
    this->data.weapon.abs.now = 0.0f;
    this->data.weapon.abs.max = record->levelup_exp;
    this->data.weapon.status[WEAPON_STAT_ATTACK] = record->status[WEAPON_STAT_ATTACK];
    this->data.weapon.status[WEAPON_STAT_DURABILITY] = record->status[WEAPON_STAT_DURABILITY];
    this->data.weapon.attribute[0] = record->attribute[0];
    this->data.weapon.attribute[1] = record->attribute[1];
    this->data.weapon.attribute[2] = record->attribute[2];
    this->data.weapon.attribute[3] = record->attribute[3];
    this->data.weapon.attribute[4] = record->attribute[4];
    this->data.weapon.attribute[5] = record->attribute[5];
    this->data.weapon.attribute[6] = record->attribute[6];
    this->data.weapon.attribute[7] = record->attribute[7];
    this->data.weapon.fusion_point = record->initial_fusion_point;
    this->data.weapon.special = record->special;
    this->data.weapon.unk_2e = 0;
    this->data.weapon.unk_30 = 0;
    message = GetItemMessage(item_no);

    if (message != nullptr) {
        dc2::text::Copy(weapon->name, dc2::text::View(message));
    }

    this->rename_flag = 0;
    return true;
}

int CGameDataUsed::CopyDataAttach(int new_item_no) {
    CDataAttach   *data = GameItemDataManage.GetAttachData(new_item_no);
    CGameDataUsed *attachment = this;

    if (data == nullptr) {
        return false;
    }

    if (new_item_no == item_no) {
        if (CheckTypeEnableStack() != 0) {
            AddNum(1, 1);
            return true;
        }
    }

    used_type = USED_ITEM_TYPE_ATTACH;
    item_no = static_cast<short>(new_item_no);
    item_type = GetItemDataType(new_item_no);

    attachment->data.attach.status[WEAPON_STAT_ATTACK] = data->status[WEAPON_STAT_ATTACK];
    attachment->data.attach.status[WEAPON_STAT_DURABILITY] = data->status[WEAPON_STAT_DURABILITY];
    attachment->data.attach.attribute[0] = data->attribute[0];
    attachment->data.attach.attribute[1] = data->attribute[1];
    attachment->data.attach.attribute[2] = data->attribute[2];
    attachment->data.attach.attribute[3] = data->attribute[3];
    attachment->data.attach.attribute[4] = data->attribute[4];
    attachment->data.attach.attribute[5] = data->attribute[5];
    attachment->data.attach.attribute[6] = data->attribute[6];
    attachment->data.attach.attribute[7] = data->attribute[7];
    attachment->data.attach.special = 0;
    attachment->data.attach.special |= data->special;
    attachment->data.attach.num = 1;
    return true;
}

int CGameDataUsed::CopyDataItem(int item_no) {
    CDataCommon *record = {};
    short       *stack = {};

    record = GetCommonItemData(item_no);

    if (record == nullptr) {
        return false;
    }

    stack = &this->data.item.num;

    if (this->item_no == item_no) {
        if (this->CheckStackRemain() > 0) {
            stack[0] = stack[0] + 1;
        }

        return true;
    }

    this->item_type = record->type;
    this->used_type = ConvertUsedItemType(this->item_type);
    this->item_no = item_no;
    stack[0] = 1;
    stack[1] = 0;
    return true;
}

int CGameDataUsed::CopyDataFish(int item_no) {
    CGameDataUsed  *fish = this;
    CDataBreedFish *record = {};
    char           *message = {};
    float           value = {};

    record = GetBreedFishInfoData(item_no);

    if (record == nullptr) {
        return false;
    }

    this->used_type = USED_ITEM_TYPE_FISH;
    this->item_no = item_no;
    this->item_type = GetItemDataType(item_no);
    message = GetItemMessage(item_no);

    if (message != nullptr) {
        dc2::text::Copy(fish->data.fish.name, dc2::text::View(message));
    }

    value = record->size / 2.0f + GetRandF(30.0f);
    fish->data.fish.size = static_cast<u16>(value - GetRandF(10.0f));
    value = 400.0f + GetRandF(500.0f);
    fish->data.fish.weight = static_cast<u16>(value + GetRandF(500.0f));
    fish->data.fish.sex = GetRandI(2);
    fish->data.fish.unk_1c = GetRandI(4);
    fish->data.fish.kind = GetRandI(4);
    fish->data.fish.hp = 100;
    fish->data.fish.fatigue = 0;
    fish->data.fish.param[BREEDFISH_STAT_BATTLE] = record->battle;
    fish->data.fish.param[BREEDFISH_STAT_BOOST] = record->boost;
    fish->data.fish.param[BREEDFISH_STAT_ENDURANCE] = record->endurance;
    fish->data.fish.param[BREEDFISH_STAT_TENACITY] = record->tenacity;
    fish->data.fish.param[BREEDFISH_STAT_STAMINA] = record->stamina;
    fish->data.fish.feeds_remaining = GetRandI(0x33) + 0xC8;
    fish->data.fish.breed_feeds_remaining = 0;
    fish->data.fish.timer = 0;
    fish->data.fish.flags = 0;
    fish->data.fish.unk_3c = GetRandI(0x100);
    fish->data.fish.race_placement_flags = 0;
    return true;
}

int CGameDataUsed::CopyDataGiftBox(int item_no) {
    if (GetItemInfoData(item_no) == nullptr) {
        return false;
    }

    used_type = USED_ITEM_TYPE_GIFT_BOX;
    this->item_no = item_no;
    item_type = GetItemDataType(item_no);
    data.giftbox.item_no[2] = 0;
    data.giftbox.item_no[1] = 0;
    data.giftbox.item_no[0] = 0;
    return true;
}

int CGameDataUsed::CopyDataItem(CGameDataUsed *other) {
    CDataCommon *record = {};
    int          total = {};

    if (other == nullptr) {
        return false;
    }

    if (0 < this->item_no && this->item_no == other->item_no) {
        if (CheckTypeEnableStack() != 0) {
            record = GetCommonItemData(this->item_no);

            if (record == nullptr) {
                return false;
            }

            total = GetNum() + other->GetNum();

            if (static_cast<short>(total) > record->stack_num) {
                return false;
            }

            AddNum(other->GetNum(), 1);
            other->Init();
            return true;
        }
    }

    GameDataSwap(this, other, 0);
    return true;
}

int CGameDataUsed::CopyDataRoboPart(int item_no) {
    CDataRoboPart *record = {};
    char          *message = {};
    ROBOPART_USED *part = {};
    float          durability = {};
    float          energy = {};

    record = GameItemDataManage.GetRoboData(item_no);

    if (record == nullptr) {
        return false;
    }

    this->used_type = USED_ITEM_TYPE_ROBO_PART;
    this->item_no = item_no;
    this->item_type = GetItemDataType(item_no);
    part = &this->data.robopart;
    durability = record->durability;
    this->data.robopart.whp.max = durability;
    this->data.robopart.whp.now = durability;
    energy = record->energy;
    this->data.robopart.energy.max = energy;
    this->data.robopart.energy.now = energy;
    this->data.robopart.defence = record->defence;
    this->data.robopart.unk_26 = record->unk_4;
    this->data.robopart.status[WEAPON_STAT_ATTACK] = record->attack;
    this->data.robopart.status[WEAPON_STAT_DURABILITY] = record->durable;
    this->data.robopart.status[2] = record->attribute[0];
    this->data.robopart.status[3] = record->attribute[1];
    this->data.robopart.status[4] = record->attribute[2];
    this->data.robopart.status[5] = record->attribute[3];
    this->data.robopart.status[6] = record->attribute[4];
    this->data.robopart.status[7] = record->attribute[5];
    this->data.robopart.status[8] = record->attribute[6];
    this->data.robopart.status[9] = record->attribute[7];
    message = GetItemMessage(item_no);

    if (message != nullptr) {
        dc2::text::Copy(part->name, dc2::text::View(message));
    }

    return true;
}

void CFishAquarium::Initialize() {
    int i = {};
    active_tank = AQUARIUM_TANK_FIRST;
    unk_2 = 0;

    for (i = 0; i < 6; i++) {
        fish_tank[i].Init();
    }

    for (i = 0; i < 4; i++) {
        sub_tank[i].Init();
    }

    for (i = 0; i < 2; i++) {
        breed_tank[i].Init();
    }

    unk_518 = 0;
    last_time = 0;
    last_day = 0;
    last_hour = 0;
}

CGameDataUsed *CFishAquarium::GetAquariumFishTop(int tank) {
    if (tank == AQUARIUM_TANK_FIRST) {
        return fish_tank;
    }

    if (tank == AQUARIUM_TANK_SECOND) {
        return sub_tank;
    }

    if (tank == AQUARIUM_TANK_BREED) {
        return breed_tank;
    }

    return nullptr;
}

int CFishAquarium::SearchAqua1NotUsed(int tank) {
    CGameDataUsed *slot = GetAquariumFishTop(tank);

    if (slot == nullptr) {
        return -1;
    }

    for (int i = 0; i < aquarium_fish_maxtbl[tank]; i++, slot++) {
        if (slot->item_no <= 0) {
            return i;
        }
    }

    return -1;
}

void CFishAquarium::FishIntoAquarium(int tank, int slot, CGameDataUsed *fish) {
    CGameDataUsed *entry = {};

    if (tank < 0 || tank > 3) {
        return;
    }

    entry = nullptr;

    if (tank == AQUARIUM_TANK_FIRST) {
        if (slot >= 0 && slot < 6) {
            entry = &fish_tank[slot];
        }
    } else if (tank == AQUARIUM_TANK_SECOND) {
        if (slot >= 0 && slot < 4) {
            entry = &sub_tank[slot];
        }
    } else if (tank == AQUARIUM_TANK_BREED) {
        if (slot >= 0 && slot < 2) {
            entry = &breed_tank[slot];
        }
    }

    if (entry == nullptr) {
        return;
    }

    (entry)->CopyGameData(fish);

    if (tank == AQUARIUM_TANK_SECOND) {
        entry->data.fish.tank_day = GetMainScene()->day;
        entry->data.fish.tank_hour = GetMainScene()->time;
    }
}

int CFishAquarium::GetAquariumFishNum(int tank) {
    int            capacity = aquarium_fish_maxtbl[tank];
    CGameDataUsed *slot = GetAquariumFishTop(tank);

    if (slot == nullptr) {
        return 0;
    }

    int count = 0;
    int i = 0;

    if (0 < capacity) {
        do {
            if (0 < slot->item_no) {
                count++;
            }

            i++;
            slot++;
        } while (i < capacity);
    }

    return count;
}

int CFishAquarium::CheckHaigouTankSex(CGameDataUsed *fish) {
    int i = 0;

    if (fish == nullptr) {
        return false;
    }

    for (; i < 2; i++) {
        if (breed_tank[i].item_no > 0 &&
            breed_tank[i].data.fish.sex == fish->data.fish.sex) {
            return false;
        }
    }

    return true;
}

void CFishAquarium::RefreshParam() {
    int   i = {};
    bool  crowded = {};
    float hour = {};
    int   in_tank = {};
    int   now = GetSaveData()->play_time;
    s64   elapsed = now - last_time;
    last_time = now;
    int day = GetMainScene()->day;
    hour = GetMainScene()->time;
    float hours = hour - last_hour;
    int   days = day - last_day;

    if (hours < 0.0f && 0 < days) {
        days--;
        hours += 24.0f;

        if (days < 0) {
            days = 0;
        }
    }

    int fatigue_step = false;
    hours += 24.0f * static_cast<float>(days);

    if (6.0f <= static_cast<float>(fptosi(hours))) {
        fatigue_step = true;
    }

    for (i = 0; i < 6; i++) {
        fish_tank[i].TimeCheck(PAL_TIMING(elapsed, (elapsed) * 6 / 5));
    }

    int fish_num = GetAquariumFishNum(AQUARIUM_TANK_SECOND);
    crowded = false;

    if (fish_num > 1) {
        crowded = true;
    }

    for (i = 0; i < 4; i++) {
        if (sub_tank[i].item_no > 0) {
            sub_tank[i].TimeCheck(PAL_TIMING(elapsed, (elapsed) * 6 / 5));
            int   tank_days = day - sub_tank[i].data.fish.tank_day;
            float tank_hours = hour - sub_tank[i].data.fish.tank_hour;

            if (tank_hours < 0.0f && 0 < tank_days) {
                tank_days--;
                tank_hours += 24.0f;

                if (tank_days < 0) {
                    tank_days = 0;
                }
            }

            in_tank = fptosi(tank_hours + 24.0f * static_cast<float>(tank_days));
            int tired = false;

            while (crowded && in_tank - 6 >= 0) {
                if (static_cast<u32>(sub_tank[i].data.fish.hp) > 15) {
                    sub_tank[i].data.fish.param[BREEDFISH_STAT_BATTLE]++;
                    sub_tank[i].AddFishHp(-5);
                    sub_tank[i].CheckParamLimmit();
                }

                in_tank -= 6;
                tired = true;
            }

            if (tired) {
                int new_day = (int) day;

                if (static_cast<float>(fptosi(hour - static_cast<float>(in_tank))) < 0.0f) {
                    new_day = (int) day - 1;
                }

                sub_tank[i].data.fish.tank_day = new_day;
                sub_tank[i].data.fish.tank_hour = hour;
            }
        }
    }

    for (i = 0; i < 2; i++) {
        breed_tank[i].TimeCheck(PAL_TIMING(elapsed, (elapsed) * 6 / 5));
    }

    if (fatigue_step) {
        last_day = day;
        last_hour = hour;
    }

    unk_518 = unk_518 % 0x534;
}

int GetShiledKitLimmit(int item_no) {
    // Gives the shield kit limit for each ridepod core.
    static unsigned char use_limmit_table[7] = {3, 6, 9, 12, 15, 18, 21};

    int index = item_no - ITEM_ID_CORE;

    if (index < 0) {
        index = 0;
    }

    if (index > 6) {
        index = 6;
    }

    return use_limmit_table[index];
}

float ROBO_DATA::AddPoint(float amount) {
    hp.AddPoint(amount);
    return hp.GetRate();
}

int ROBO_DATA::GetDefenceVol() {
    return parts[ROBO_PART_BODY].data.robopart.defence + (shield_kit_num << 2);
}

BASE_MONSTER_TBL *GetMonsterBaseInfo(int monster_no) {
    return GetMonsterTable(monster_no);
}

MOS_HENGE_PARAM *GetMonsterHengeParam(int monster_no) {
    for (int i = 0; i < 57; i++) {
        if (mos_henge_param[i].monster_id == monster_no) {
            return &mos_henge_param[i];
        }
    }

    return nullptr;
}

int MOS_CHANGE_PARAM::CheckClassChange() {
    if (class_level >= 3) {
        return false;
    }

    return class_level < level / 25;
}

int MOS_CHANGE_PARAM::GetDegreeLevel() {
    int degree = level / 6;

    if (degree > 15) {
        degree = 15;
    }

    return degree;
}

int MOS_CHANGE_PARAM::LevelUp() {
    if (abs.CheckFill() != 0) {
        if (level < 98) {
            abs.now = 0;
            int bonus = 0;

            if (level > 49) {
                bonus = (level - 49) * 25;
            }

            abs.max = static_cast<float>(level * 100 + 100 + bonus);
            level = level + 1;
            return true;
        }
    }

    return false;
}

void CMonsterBox::Initialize() {
    memset(this, 0, sizeof(*this));

    for (int i = 0; i < 64; i++) {
        monster[i].no = i;
        monster[i].hp.max = 64.0f;
        monster[i].hp.now = 64.0f;
        monster[i].abs.max = 100.0f;
    }
}

MOS_CHANGE_PARAM *CMonsterBox::GetMonsterBajjiData(int monster_no) {
    if (monster_no <= 0 || monster_no >= 64) {
        return nullptr;
    }

    return &monster[monster_no - 1];
}

MOS_CHANGE_PARAM *CMonsterBox::GetMonsterBajjiDataByMonsterID(int monster_id) {
    return GetMonsterBajjiData(get_gajji_id_from_monster_progress_table(monster_id, nullptr) + 1);
}

void CMonsterBox::EnableChange(int monster_no) {
    int               level[8];
    MOS_CHANGE_PARAM *record = GetMonsterBajjiData(monster_no);

    if (record != nullptr) {
        record->enable = 1;
        record->progress = get_default_monster_progresstbl(monster_no - 1);
        get_monster_tbl_bajjilevel(level, monster_no - 1, -1, 0);
        record->monster_id = level[0];
    }
}

int CMonsterBox::IsChange(int monster_no) {
    MOS_CHANGE_PARAM *record = GetMonsterBajjiData(monster_no);

    if (record != nullptr) {
        return record->enable;
    }

    return false;
}

void CMonsterBox::AllCure() {
    for (int i = 0; i < 64; i++) {
        monster[i].hp.SetFillRate(1.0f);
    }
}

/**
 *
 * Finds the fishing record slot assigned to a fish item number.
 *
 */
static int GetConvertIndexFromFishNo(int fish_no) {
    for (int index = 0; 0 < fish_record_dataindex_convert[index]; index++) {
        if (fish_no == fish_record_dataindex_convert[index]) {
            return index;
        }
    }

    return -1;
}

CFishingRecord::CFishingRecord() {
    memset(this, 0, sizeof(*this));
}

FISH_RECORD *CFishingRecord::GetFishRecord(int fish_no) {
    int index = GetConvertIndexFromFishNo(fish_no);

    if (index < 0) {
        return nullptr;
    }

    return &record[index];
}

int CFishingRecord::CheckRecordFish(int fish_no, float size, float weight) {
    FISH_RECORD *record = GetFishRecord(fish_no);
    int          result = {};

    if (record == nullptr) {
        return 0;
    }

    result = 0;

    if (record->size < size) {
        record->prev_size = record->size;
        result |= FISH_RECORD_UPDATE_SIZE;
        record->size = size;
    }

    if (record->weight < weight) {
        record->prev_weight = record->weight;
        result |= FISH_RECORD_UPDATE_WEIGHT;
        record->weight = weight;
    }

    record->num = record->num + 1;

    if (record->num > 999999) {
        record->num = 999999;
    }

    return result;
}

void CFishingTournament::Initialize() {
    memset(this, 0, sizeof(*this));
}

void CFishingTournament::ResetRecord() {
    memset(entry, 0, sizeof(entry));
}

int CFishingTournament::EntryFish(int item_no, int size, int weight) {
    for (int i = 0; i < 10; i++) {
        if (entry[i].item_no <= 0) {

            entry[i].item_no = item_no;
            entry[i].size = size;
            entry[i].weight = weight;
            break;
        }
    }

    return EntryRemain();
}

int CFishingTournament::EntryRemain() {
    int used = 0;
    int i = 0;

    do {
        if (entry[i].item_no > 0) {
            used += 1;
        }

        i += 1;
    } while (i < 10);

    return 10 - used;
}

FISH_TOURNAMENT_ENTRY *CFishingTournament::GetRecord(int index) {
    if (index < 0 || index >= 10) {
        return nullptr;
    }

    return &entry[index];
}

void CFishingTournament::SetRank(int rank) {
    if (rank < 0) {
        rank = 0;
    }

    if (rank > 100) {
        rank = 100;
    }

    this->rank = rank;
}

void CFishingTournament::SortRecord() {
    FISH_TOURNAMENT_ENTRY temp{};
    int                   i = 0;

    do {
        FISH_TOURNAMENT_ENTRY *slot = &entry[i];

        if (slot->item_no > 0) {
            int j = i;

            if (j < 10) {
                do {
                    if (slot->weight < entry[j].weight) {
                        dc2::memory::CopyTrackedBytes(&temp, slot, sizeof(FISH_TOURNAMENT_ENTRY));
                        dc2::memory::CopyTrackedBytes(slot, &entry[j], sizeof(FISH_TOURNAMENT_ENTRY));
                        slot = &entry[j];
                        dc2::memory::CopyTrackedBytes(slot, &temp, sizeof(FISH_TOURNAMENT_ENTRY));
                        i = -1;
                        break;
                    }

                    j++;
                } while (j < 10);
            }
        }

        i++;
    } while (i < 10);
}

int CFishingTournament::CalcTopWeight() {
    this->SortRecord();
    return entry[2].weight + (entry[0].weight + entry[1].weight);
}

void CUserDataManager::Initialize() {
    // Gives the initial health capacity of the two human characters.
    static float lifetbl[2] = {32.0f, 48.0f};

    int i = {};
    memset(this, 0, sizeof(CUserDataManager));
    active_chr_no = USER_CHARA_MAX;
    party_member = 0;
    chara_change = 0;
    JoinPartyMember(USER_CHARA_MAX);
    EnableCharaChange(USER_CHARA_MAX);
    monster_id = -1;
    money = 0;
    yarikomi_medal = 0;
    aquarium.Initialize();
    invent_data.Initialize();

    for (i = 0; i < 150; i++) {
        used_data[i].Init();
    }

    for (i = 0; i < 32; i++) {
        party_chara[i].chara_no = -1;
        party_chara[i].status = 0;
    }

    unk_44dc8 = 0;
    LanguageEquipChange();

    for (i = 0; i < USER_CHARA_ROBO; i++) {
        CHARA_DATA *chara = &chara_data[i];
        float       life = lifetbl[i];
        chara->hp.max = life;
        chara->hp.now = life;
        chara->active_item[0].Init();
        chara->active_item[1].Init();
        chara->active_item[2].Init();
    }

    chara_data[USER_CHARA_MAX].defence = 4;
    chara_data[USER_CHARA_MONICA].defence = 8;
    memset(&robo_data, 0, sizeof(ROBO_DATA));
    SetRoboName(GetRoboNameDefault());
    monster_box.Initialize();

    for (int j = 0; j < 150; j++) {
        used_data[j].Init();
    }
}

void CUserDataManager::RefreshParam() {
    RefreshNPCStatus(0);
    int now = static_cast<int>(GetSaveData()->play_time);
    int elapsed = static_cast<int>(now - last_refresh_time);

    for (int slot = 0; slot < 150; slot++) {
        used_data[slot].TimeCheck(PAL_TIMING(elapsed, (elapsed) * 6 / 5));
    }

    unk_451d0 = unk_451d0 % 0x534;
    aquarium.RefreshParam();
    last_refresh_time = now;
}

CGameDataUsed *CUserDataManager::GetUsedDataPtr(int index) {
    if (index < 0 || index >= 150) {
        return nullptr;
    }

    return &used_data[index];
}

CHARA_DATA *CUserDataManager::GetCharaDataPtr(int chara_no) {
    if (chara_no == USER_CHARA_MAX || chara_no == USER_CHARA_MONICA) {
        return &chara_data[chara_no];
    }

    return nullptr;
}

COMMON_GAGE *CUserDataManager::GetCharaHpGage(int chara_no) {
    unsigned int id = chara_no;

    if (id <= USER_CHARA_MONICA || id == USER_CHARA_MONSTER) {
        if (id == USER_CHARA_MONSTER) {
            id = USER_CHARA_MONICA;
        }

        return &chara_data[id].hp;
    }

    if (id == USER_CHARA_ROBO) {
        return &robo_data.hp;
    }

    return nullptr;
}

int CUserDataManager::AddHp(int chara_no, int amount) {
    COMMON_GAGE *gage = GetCharaHpGage(chara_no);

    if (gage != nullptr) {
        gage->AddPoint(static_cast<float>(amount));
        return fptosi(gage->now);
    }

    return 0;
}

float CUserDataManager::GetHp(int chara_no) {
    COMMON_GAGE *gage = GetCharaHpGage(chara_no);

    if (gage != nullptr) {
        return static_cast<float>(fptosi(gage->now));
    }

    return 0.0f;
}

float CUserDataManager::AddHp_Rate(int chara_no, float rate) {
    COMMON_GAGE *gage = GetCharaHpGage(chara_no);

    if (gage == nullptr) {
        return 0.0f;
    }

    gage->AddRate(rate);

    if (gage->now < 1.0f) {
        gage->now = 1.0f;
    }

    return gage->GetRate();
}

COMMON_GAGE *CUserDataManager::GetWHpGage(int group, int member) {
    if (group == USER_CHARA_ROBO) {
        return &robo_data.parts[ROBO_PART_ARM].data.robopart.whp;
    }

    if (group == USER_CHARA_MONSTER) {
        MOS_CHANGE_PARAM *monster = monster_box.GetMonsterBajjiData(monster_id);

        if (monster != nullptr) {
            return &monster->hp;
        }
    }

    if (group == USER_CHARA_MAX || group == USER_CHARA_MONICA) {
        if (member < 0 || member >= 2) {
            return nullptr;
        }

        return &chara_data[group].equip[member].data.weapon.whp;
    }

    return nullptr;
}

COMMON_GAGE *CUserDataManager::GetAbsGage(int group, int member) {
    if (group == USER_CHARA_ROBO) {
        return &robo_data.abs;
    }

    if (group == USER_CHARA_MONSTER) {
        MOS_CHANGE_PARAM *monster = monster_box.GetMonsterBajjiData(monster_id);

        if (monster != nullptr) {
            return &monster->abs;
        }
    }

    if (group == USER_CHARA_MAX || group == USER_CHARA_MONICA) {
        if (member < 0 || member >= 2) {
            return nullptr;
        }

        return &chara_data[group].equip[member].data.weapon.abs;
    }

    return nullptr;
}

int CUserDataManager::AddWhp(int group, int member, int amount) {
    COMMON_GAGE *gage = GetWHpGage(group, member);

    if (gage == nullptr) {
        return 0;
    }

    gage->AddPoint(static_cast<float>(amount));
    return fptosi(gage->now);
}

int CUserDataManager::GetWhp(int group, int member, int *max_out) {
    COMMON_GAGE *gage = GetWHpGage(group, member);

    if (gage == nullptr) {
        return 0;
    }

    if (max_out != nullptr) {
        *max_out = fptosi(gage->max);
    }

    return fptosi(gage->now);
}

int CUserDataManager::AddAbs(int group, int member, int amount) {
    if (group == USER_CHARA_ROBO) {
        AddRoboAbs(static_cast<float>(amount));
        return fptosi(GetRoboAbs());
    }

    COMMON_GAGE *gage = GetAbsGage(group, member);

    if (gage == nullptr) {
        return 0;
    }

    gage->AddPoint(static_cast<float>(amount));
    return fptosi(gage->now);
}

int CUserDataManager::GetAbs(int group, int member, int *max_out) {
    if (group == USER_CHARA_ROBO) {
        if (max_out != nullptr) {
            *max_out = 0;
        }

        return fptosi(GetRoboAbs());
    }

    COMMON_GAGE *gage = GetAbsGage(group, member);

    if (gage == nullptr) {
        return 0;
    }

    if (max_out != nullptr) {
        *max_out = fptosi(gage->max);
    }

    return fptosi(gage->now);
}

void CUserDataManager::JoinPartyMember(int chara_no) {
    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_MONSTER) {
        return;
    }

    party_member |= (1 << chara_no) & 0xFFFF;
}

void CUserDataManager::LeavePartyMember(int chara_no) {
    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_MONSTER) {
        return;
    }

    party_member &= ~(1 << chara_no) & 0xFFFF;
}

int CUserDataManager::GetNowPartyMember() {
    int mask = party_member;
    int result = mask;

    if (SearchItemOnItemBrd(ITEM_ID_BADGE_BOX, ITEM_BOARD_MAIN) != nullptr) {
        result = mask | (1 << USER_CHARA_MONSTER);
    }

    return result;
}

void CUserDataManager::EnableCharaChange(int chara_no) {
    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_MONSTER) {
        return;
    }

    chara_change |= (1 << chara_no) & 0xFFFF;
}

void CUserDataManager::DisableCharaChange(int chara_no) {
    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_MONSTER) {
        return;
    }

    chara_change &= ~(1 << chara_no) & 0xFFFF;
}

int CUserDataManager::CheckEnableCharaChange(int chara_no, int *out) {
    int allowed = {};
    int flag = GetEnableCharaChangeFlag();
    allowed = false;

    if (flag & (1 << chara_no)) {
        allowed = true;
    }

    int alive = true;
    int able = true;

    if (chara_no == USER_CHARA_MAX || chara_no == USER_CHARA_MONICA) {
        if (chara_data[chara_no].hp.now <= 0.0f) {
            alive = false;
        }

        int status = GetCharaStatusAttirbute(chara_no);

        if ((status & CHARA_STATUS_STOP) != 0 || (status & CHARA_STATUS_STONE) != 0) {
            able = false;
        }
    }

    if (chara_no == USER_CHARA_ROBO) {
        if (robo_data.hp.now <= 0.0f || chara_data[USER_CHARA_MAX].hp.now <= 0.0f) {
            alive = false;
        }
    }

    int forbidden = {};

    if (chara_no == USER_CHARA_MONSTER) {
        if (chara_data[USER_CHARA_MONICA].hp.now <= 0.0f) {
            alive = false;
        }
    }

    forbidden = false;
    DNG_BATTLE_AREA *scene = &GetMainScene()->battle_area;

    if (scene != nullptr) {
        u16 flags = scene->floor_status;

        if (flags & DNG_FLOOR_DISABLE_MAX) {
            forbidden = true;
        }

        if (flags & DNG_FLOOR_DISABLE_MONICA) {
            forbidden = true;
        }
    }

    int result = {};

    if (out != nullptr) {
        *out = 0;

        if (alive != 0) {
            *out |= CHARA_CHANGE_REASON_ALIVE;
        }

        if (forbidden != 0) {
            *out |= CHARA_CHANGE_REASON_FLOOR_LIMITED;
        }

        if (able != 0) {
            *out |= CHARA_CHANGE_REASON_STATUS_OK;
        }
    }

    result = allowed != 0;

    if (result != 0) {
        result = alive != 0;
    }

    if (result != 0) {
        result = able != 0;
    }

    return result & 0xFF;
}

int CUserDataManager::CheckQuickChange(int chara_no, int *out) {
    int state = 0;
    int party_chara = GetNowPartyMember();

    if (party_chara & (1 << chara_no)) {
        state |= QUICK_CHANGE_STATE_IN_PARTY;
    }

    int enabled = CheckEnableCharaChange(chara_no, out);
    int can_change = 0;

    if (enabled != 0) {
        state |= QUICK_CHANGE_STATE_ENABLED;
        can_change = 1;
    }

    if (chara_no == USER_CHARA_MONSTER) {
        CGameDataUsed *badge_item = SearchItemOnItemBrd(ITEM_ID_BADGE_BOX, ITEM_BOARD_MAIN);
        state = 0;
        int          changeable = {};
        int          i = {};
        CMonsterBox *box = {};
        box = &monster_box;
        changeable = 0;
        i = 0;
        int former_monster = monster_id;

        do {
            if (box->IsChange(i + 1) != 0) {
                changeable++;

                if (monster_id < 0) {
                    monster_id = box->monster[i].monster_id;
                }
            }

            i++;
        } while (i < 10);

        if (badge_item != nullptr && 0 < changeable) {
            state |= QUICK_CHANGE_STATE_IN_PARTY;

            if (enabled != 0) {
                state |= QUICK_CHANGE_STATE_ENABLED;

                if (can_change == 0) {
                    state &= ~QUICK_CHANGE_STATE_ENABLED;
                }
            }

            MOS_CHANGE_PARAM *badge = box->GetMonsterBajjiDataByMonsterID(former_monster);

            if (badge != nullptr && badge->hp.GetRate() <= 0.0f) {
                state &= ~QUICK_CHANGE_STATE_ENABLED;
            }
        }
    }

    int status = GetCharaStatusAttirbute(active_chr_no);

    if ((status & CHARA_STATUS_STOP) != 0 || (status & CHARA_STATUS_STONE) != 0) {
        state &= ~QUICK_CHANGE_STATE_ENABLED;
    }

    return state;
}

void CUserDataManager::EnableCharaChangeMask(int chara_no) {
    chara_change_mask |= (1 << chara_no) & 0xFF;
}

void CUserDataManager::DisableCharaChangeMask(int chara_no) {
    chara_change_mask &= ~(1 << chara_no) & 0xFF;
}

void CUserDataManager::InitCharaChangeMask() {
    chara_change_mask = (1 << USER_CHARA_NUM) - 1;
}

u32 CUserDataManager::GetEnableCharaChangeFlag() {
    int           party_chara = GetNowPartyMember();
    int           mask = chara_change & chara_change_mask;
    CharaBitTable bits = {
        {1 << USER_CHARA_MAX, 1 << USER_CHARA_MONICA,
         1 << USER_CHARA_ROBO, 1 << USER_CHARA_MONICA}
    };

    for (int chara_no = 0; chara_no < USER_CHARA_NUM; chara_no++) {
        if ((party_chara & bits.bit[chara_no]) == 0) {
            mask &= ~(1 << chara_no);
        }
    }

    DNG_BATTLE_AREA *scene = &GetMainScene()->battle_area;

    if (scene != nullptr) {
        u16 flags = scene->floor_status;

        if (flags & DNG_FLOOR_DISABLE_MAX) {
            mask &= ~((1 << USER_CHARA_MAX) | (1 << USER_CHARA_ROBO));
        }

        if (flags & DNG_FLOOR_DISABLE_MONICA) {
            mask &= ~((1 << USER_CHARA_MONICA) | (1 << USER_CHARA_MONSTER));
        }
    }

    return mask;
}

u16 *CUserDataManager::GetCharaStatusAttirbutePtr(int chara_no) {
    u16 *attr = {};

    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_MONSTER) {
        return nullptr;
    }

    attr = nullptr;

    if (chara_no < USER_CHARA_ROBO) {
        attr = &chara_data[chara_no].status_attr;
    }

    if (chara_no == USER_CHARA_ROBO) {
        attr = nullptr;
    }

    if (chara_no == USER_CHARA_MONSTER) {
        attr = nullptr;
    }

    return attr;
}

int CUserDataManager::SetCharaStatusAttirbute(int chara_no, unsigned int attr, int mode) {
    u16 *word = GetCharaStatusAttirbutePtr(chara_no);

    if (word == nullptr) {
        return 0;
    }

    if (chara_no == USER_CHARA_ROBO) {
        return 0;
    }

    if (mode == CHARA_STATUS_ATTR_MODE_CLEAR) {
        *word &= ~attr;
    } else {
        if (*word & CHARA_STATUS_POWER) {
            attr &= ~(CHARA_STATUS_POISON | CHARA_STATUS_SLOW);
        }

        if (attr & CHARA_STATUS_POWER) {
            attr &= ~(CHARA_STATUS_POISON | CHARA_STATUS_SLOW);
            *word &= ~CHARA_STATUS_POISON;
            *word &= ~CHARA_STATUS_SLOW;
        }

        *word = *word | attr;
    }

    return *word;
}

int CUserDataManager::SetCharaStatusAttirbuteVol(int chara_no, unsigned int attr, int value) {
    int result = SetCharaStatusAttirbute(chara_no, attr, CHARA_STATUS_ATTR_MODE_ADD);

    if (chara_no == USER_CHARA_MAX || chara_no == USER_CHARA_MONICA) {
        CHARA_DATA *chara = &chara_data[USER_CHARA_MONICA];

        if (chara_no == USER_CHARA_MAX) {
            chara = &chara_data[USER_CHARA_MAX];
        }

        if (attr & CHARA_STATUS_POWER) {
            chara->status_time[0] = value;
        }

        if (attr & CHARA_STATUS_SLOW) {
            chara->status_time[1] = value;
        }

        if (attr & CHARA_STATUS_STOP) {
            chara->status_time[2] = value;
        }

        if (attr & CHARA_STATUS_STONE) {
            chara->status_time[3] = value;
        }
    }

    if (chara_no == USER_CHARA_ROBO) {
        ROBO_DATA *robot = &robo_data;

        if (attr & CHARA_STATUS_SLOW) {
            robot->status_time[0] = value;
        }

        if (attr & CHARA_STATUS_STOP) {
            robot->status_time[1] = value;
        }

        if (attr & CHARA_STATUS_STONE) {
            robot->status_time[2] = value;
        }
    }

    if (chara_no == USER_CHARA_MONSTER) {
        MOS_CHANGE_PARAM *badge = GetMonsterBajjiDataPtrMosId(monster_id);

        if (badge != nullptr) {
            if (attr & CHARA_STATUS_POWER) {
                badge->power_time = value;
            }

            if (attr & CHARA_STATUS_POISON) {
                badge->poison_time = value;
            }
        }
    }

    return result;
}

int CUserDataManager::GetCharaStatusAttirbute(int chara_no) {
    u16 *attr = GetCharaStatusAttirbutePtr(chara_no);

    if (attr != nullptr) {
        return *attr;
    }

    return 0;
}

MOS_CHANGE_PARAM *CUserDataManager::GetMonsterBajjiDataPtr(int monster_no) {
    return monster_box.GetMonsterBajjiData(monster_no);
}

MOS_CHANGE_PARAM *CUserDataManager::GetMonsterBajjiDataPtrMosId(int monster_id) {
    return monster_box.GetMonsterBajjiDataByMonsterID(monster_id);
}

int CUserDataManager::GetItemBoardOverNum() {
    if (GetSaveData()->GetBitFlag(SAVE_FLAG_ITEM_BOARD_EXPANDED) != 0) {
        return 6;
    }

    return 12;
}

int CUserDataManager::GetItemBoardMaxNum(int board) {
    int size = 0;

    if (board == ITEM_BOARD_MAIN) {
        size = 0x8A;
    }

    if (GetSaveData()->GetBitFlag(SAVE_FLAG_ITEM_BOARD_EXPANDED) == 1) {
        if (board == ITEM_BOARD_MAIN) {
            size = 0x90;
        }
    }

    int result = size;

    if (board == ITEM_BOARD_ALL) {
        result = 150;
    }

    return result;
}

void CUserDataManager::SetActiveChrNo(int chara_no) {
    active_chr_no = chara_no;
    CBattleCharaInfo *info = GetBattleCharaInfo();

    if (info != nullptr) {
        info->SetChrNo(chara_no);
    }
}

void CUserDataManager::SetRoboName(char *name) {
    if (name != nullptr) {
        dc2::text::Copy(robo_data.name, dc2::text::View(name));
    }
}

char *CUserDataManager::GetRoboName() {
    return robo_data.name;
}

char *CUserDataManager::GetRoboNameDefault() {
    // Gives the default ridepod name for each language.
    static char *robo_nametable[7] = {
        "\x83\x89\x83"
        "C\x83h\x83|\x83"
        "b\x83h",
        "Ridepod",
        "Robomobil",
        "Ridepod",
        "Robomobile",
        "Ridepod",
        "Ridepod",
    };

    return robo_nametable[LanguageCode];
}

void CUserDataManager::SetVoiceUnit(int fitted) {
    robo_data.voice_unit = fitted;

    if (fitted != 0) {
        this->SetRoboVoiceFlag(1);
    }
}

int CUserDataManager::CheckVoiceUnit() {
    return robo_data.voice_unit;
}

void CUserDataManager::SetRoboVoiceFlag(int flag) {
    robo_data.voice_flag = flag;
}

int CUserDataManager::CheckRoboVoiceFlag() {
    int enabled = robo_data.voice_unit != 0;

    if (enabled != 0) {
        enabled = robo_data.voice_flag != 0;
    }

    return enabled & 0xFF;
}

float CUserDataManager::AddRoboAbs(float amount) {
    float value = (robo_data.abs.now + amount);
    robo_data.abs.now = value;

    if (value < 0.0f) {
        robo_data.abs.now = 0.0f;
    }

    if (99999.0f < robo_data.abs.now) {
        robo_data.abs.now = 99999.0f;
    }

    return robo_data.abs.now;
}

float CUserDataManager::GetRoboAbs() {
    return robo_data.abs.now;
}

int CUserDataManager::CheckCapacity() {
    int i = 0;

    for (; i < 150; i++) {
        CGameDataUsed *item = &used_data[i];

        if (item->item_type == ITEM_DATA_ROBO_CORE) {
            CDataItem *info = GetItemInfoData(item->item_no);

            if (info != nullptr) {
                return info->value[0];
            }
        }
    }

    return 0;
}

int CUserDataManager::CheckRobotCore() {
    for (int i = 0; i < 150; i++) {
        if (used_data[i].item_type == ITEM_DATA_ROBO_CORE) {
            return used_data[i].item_no;
        }
    }

    return -1;
}

int CUserDataManager::GetDefenceVol(int chara_no) {
    if (chara_no == USER_CHARA_MAX || chara_no == USER_CHARA_MONICA) {
        CHARA_DATA *chara = &chara_data[chara_no];

        if (chara == nullptr) {
            return 0;
        }

        return chara->defence;
    }

    if (chara_no == USER_CHARA_ROBO) {
        return robo_data.GetDefenceVol();
    }

    if (chara_no == USER_CHARA_MONSTER) {
        CHARA_DATA *monster = &chara_data[USER_CHARA_MONICA];

        if (monster != nullptr) {
            return monster->defence;
        }
    }

    return 0;
}

void CUserDataManager::JoinPartyChara(int chara_no, int status, int unused) {
    if (chara_no <= 0 || chara_no > 32) {
        return;
    }

    PARTY_CHARA_INFO *slot = &party_chara[chara_no - 1];
    slot->status = status;
    slot->chara_no = chara_no;
    NPC_BASE_DATA *npc = GetPartyNPCData(chara_no);

    if (npc != nullptr) {
        slot->point = npc->max_npc_point;
    }
}

void CUserDataManager::SetPartyCharaStatus(int chara_no, int status) {
    int index = chara_no - 1;

    if (index < 0 || index >= 32) {
        return;
    }

    if (status == PARTY_CHARA_STATUS_JOIN) {
        JoinPartyChara(chara_no, PARTY_CHARA_STATUS_JOINED, index);
        return;
    }

    if (status == 0) {
        party_chara[index].status = status;
        return;
    }

    if (status & PARTY_CHARA_STATUS_IN_PARTY) {
        int previous_status = party_chara[index].status;

        for (int other = 0; other < 32; other++) {
            u16 other_status = party_chara[other].status;

            if (other_status != 0 && other != index && (other_status & PARTY_CHARA_STATUS_IN_PARTY)) {
                if (other_status & PARTY_CHARA_STATUS_IN_HOUSE) {
                    party_chara[other].status = PARTY_CHARA_STATUS_IN_HOUSE;
                } else {
                    party_chara[other].status = PARTY_CHARA_STATUS_JOINED;
                }
            }
        }

        if (previous_status & PARTY_CHARA_STATUS_IN_HOUSE) {
            party_chara[index].status |= static_cast<u16>(status);
        } else {
            party_chara[index].status = status;
        }

        return;
    }

    if ((status & PARTY_CHARA_STATUS_JOINED) || (status & PARTY_CHARA_STATUS_IN_HOUSE)) {
        if (status & PARTY_CHARA_STATUS_JOINED) {
            index = chara_no - 1;
            party_chara[index].status = status;
        }

        if (status & PARTY_CHARA_STATUS_IN_HOUSE) {
            index = chara_no - 1;
            party_chara[index].status &= ~PARTY_CHARA_STATUS_JOINED;
            party_chara[index].status |= static_cast<u16>(status);
        }
    }
}

int CUserDataManager::GetPartyCharaStatus(int chara_no) {
    int index = chara_no - 1;

    if (index < 0 || index >= 32) {
        return 0;
    }

    return party_chara[index].status;
}

int CUserDataManager::NowPartyCharaID() {
    for (int i = 0; i < 32; i++) {
        if (party_chara[i].status & PARTY_CHARA_STATUS_IN_PARTY) {
            return i + 1;
        }
    }

    return -1;
}

void CUserDataManager::LeaveHouse(int chara_no) {
    int was_in_party = GetPartyCharaStatus(chara_no) & PARTY_CHARA_STATUS_IN_PARTY;

    int flag = false;

    if (was_in_party) {
        flag = true;
    }

    SetPartyCharaStatus(chara_no, PARTY_CHARA_STATUS_JOINED);

    if (flag) {
        SetPartyCharaStatus(chara_no, PARTY_CHARA_STATUS_IN_PARTY);
    }
}

PARTY_CHARA_INFO *CUserDataManager::GetPartyCharaInfo(int chara_no) {
    if (chara_no <= 0 || chara_no > 32) {
        return nullptr;
    }

    return &party_chara[chara_no - 1];
}

int CUserDataManager::UseNpcAbility(int npc_no, int ability_no, int consume) {
    int               usable = false;
    PARTY_CHARA_INFO *member = GetPartyCharaInfo(npc_no);
    NPC_BASE_DATA    *npc_data = GetPartyNPCData(npc_no);

    if (member == nullptr || npc_data == nullptr) {
        return false;
    }

    short gauge = member->point;
    u8    cost = npc_data->ability_cost[ability_no];

    if (cost <= gauge) {
        usable = true;

        if (consume != 0) {
            member->point = gauge - (cost & 0xFF);

            if (member->point < 0) {
                member->point = 0;
            }
        }
    }

    return usable;
}

void CUserDataManager::AllWeaponRepair() {
    int i = 0;

    for (; i < 150; i++) {
        CGameDataUsed *item = &used_data[i];

        if (item->used_type == USED_ITEM_TYPE_ROBO_PART) {
            item->Repair(999);
        }
    }

    robo_data.parts[ROBO_PART_ARM].Repair(999);
    robo_data.AddPoint(999.0f);
}

void CUserDataManager::RefreshNPCStatus(int mode) {
    CGameDataUsed *repair_item[144];
    int            i = {};
    int            uses = {};
    int            day = GetSaveData()->day;
    float          now = GetSaveData()->now_time;
    int            refresh = false;
    int            days = day - npc_refresh_day;
    float          elapsed = now - npc_refresh_hour;

    if (elapsed < 0.0f) {
        days--;
        elapsed += 24.0f;

        if (days < 0) {
            days = 0;
        }
    }

    elapsed += 24.0f * static_cast<float>(days);

    if (1.0f <= elapsed) {
        refresh = true;
    }

    if (refresh != 0) {
        int time = static_cast<int>(elapsed);

        if (NowPartyCharaID() == 0xB) {
            if (0 < time) {
                int repair_num = 0;

                for (i = 0; i < 144; i++) {
                    CGameDataUsed *item = GetUsedDataPtr(i);

                    if (item->used_type == USED_ITEM_TYPE_WEAPON && item->IsRepair() != 0) {
                        repair_item[repair_num++] = item;
                    }
                }

                if (0 < repair_num) {
                    for (uses = 0; uses < time; uses++) {
                        if (UseNpcAbility(0xB, 3, 1) == 0) {
                            time = uses;
                            break;
                        }
                    }

                    for (i = 0; i < repair_num; i++) {
                        repair_item[i]->Repair(time * 2);
                    }
                }
            }
        }

        for (int chara = 1; chara < 32; chara++) {
            PARTY_CHARA_INFO *info = GetPartyCharaInfo(chara);
            NPC_BASE_DATA    *npc = GetPartyNPCData(chara);

            if (info != nullptr && npc != nullptr && !(info->status & PARTY_CHARA_STATUS_IN_PARTY)) {
                s8    max_point = npc->max_npc_point;
                float gain = static_cast<float>(max_point) * elapsed / 24.0f;

                if (gain < 1.0f) {
                    gain = 1.0f;
                }

                float total = static_cast<float>(info->point) + gain;

                if (1000.0f < total) {
                    info->point = max_point;
                } else {
                    info->point = static_cast<int>(total);
                }

                if (npc->max_npc_point < info->point) {
                    info->point = npc->max_npc_point;
                }
            }
        }

        unk_44dc8 = unk_44dc8 % 0x534;
        npc_refresh_day = day;
        GetFloatCommaValue(elapsed);
        npc_refresh_hour = GetSaveData()->now_time;
    }
}

int CUserDataManager::GetFishingRodNo() {
    return chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].item_no;
}

int CUserDataManager::NowFishingStyle() {
    CGameDataUsed *rod = &chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE];

    if (rod != nullptr) {
        return rod->IsFishingRod();
    }

    return false;
}

CGameDataUsed *CUserDataManager::GetActiveEsa() {
    return GetActiveEsa(GetFishingRodNo());
}

CGameDataUsed *CUserDataManager::GetActiveEsa(int rod_no) {
    if (rod_no == ITEM_ID_FISHING_ROD) {
        return &esa[0];
    }

    if (rod_no == ITEM_ID_LURE_ROD) {
        return &esa[1];
    }

    return nullptr;
}

int CUserDataManager::GetFishBait() {
    int rod = GetFishingRodNo();

    if (rod == ITEM_ID_FISHING_ROD) {
        return esa[0].item_no;
    }

    if (rod == ITEM_ID_LURE_ROD) {
        return esa[1].item_no;
    }

    return 0;
}

void CUserDataManager::DeleteBait() {
    CGameDataUsed *bait = GetActiveEsa();

    GetFishingRodNo();

    if (bait != nullptr) {
        bait->DeleteNum(1);
    }
}

int CUserDataManager::GetFishInAquarium(int fish_no, float size, float weight) {
    CGameDataUsed fish;
    int           i = {};

    CopyGameData(&fish, fish_no);
    fish.data.fish.size = fptosi(1000.0f * size);
    fish.data.fish.weight = fptoui(weight);
    fish.data.fish.unk_1c = GetRandI(3) + 1;
    fish.data.fish.hp = 100;
    fish.data.fish.param[BREEDFISH_STAT_BATTLE] += GetRandI(4);
    fish.data.fish.param[BREEDFISH_STAT_STAMINA] += GetRandI(4);
    fish.data.fish.param[BREEDFISH_STAT_BOOST] += GetRandI(3);
    fish.data.fish.param[BREEDFISH_STAT_ENDURANCE] += GetRandI(3);
    fish.data.fish.param[BREEDFISH_STAT_TENACITY] += GetRandI(3);
    fish.data.fish.feeds_remaining = GetRandI(0x33) + 200;
    fish.data.fish.breed_feeds_remaining = 0;
    CGameDataUsed *slot = SearchSpaceUsedDataPtr();

    if (slot != nullptr) {
        slot->CopyGameData(&fish);
        return FISH_STORE_KEPT;
    }

    if (GetNumSameItem(ITEM_ID_AQUARIUM) != 0) {
        if (FishInAquarium(&fish, AQUARIUM_TANK_FIRST) != 0) {
            return FISH_STORE_KEPT;
        }
    }

    i = 0;

    if (0 < GetItemBoardOverNum()) {
        do {
            CGameDataUsed *overflow = &used_data[i + GetItemBoardMaxNum(ITEM_BOARD_MAIN)];

            if (overflow->item_no <= 0) {
                overflow->CopyGameData(&fish);
                return FISH_STORE_OVERFLOW;
            }

            i++;
        } while (i < GetItemBoardOverNum());
    }

    return FISH_STORE_NO_ROOM;
}

int CUserDataManager::CheckFishRecordUpdate(int fish_no, float size, float weight) {
    CFishingRecord *log = &fish_record;

    if (log != nullptr) {
        return log->CheckRecordFish(fish_no, size, weight);
    }

    return 0;
}

void CUserDataManager::GetFishRecord(int fish_no, float *size_out, float *weight_out) {
    CFishingRecord *log = &fish_record;

    if (log != nullptr) {
        FISH_RECORD *record = log->GetFishRecord(fish_no);

        if (record != nullptr) {
            if (size_out != nullptr) {
                *size_out = record->size;
            }

            if (weight_out != nullptr) {
                *weight_out = record->weight;
            }
        }
    }
}

void CUserDataManager::GetRodStatus(int *out) {
    if (out != nullptr && GetFishingRodNo() > 0) {
        out[0] = chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].data.weapon.attribute[0];
        out[1] = chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].data.weapon.attribute[1];
        out[2] = chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].data.weapon.attribute[2];
        out[3] = chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].data.weapon.attribute[3];
        out[4] = chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].data.weapon.attribute[4];
    }
}

int CUserDataManager::AddFp(int points) {
    if (GetFishingRodNo() <= 0) {
        return 0;
    }

    return chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].AddFusionPoint(points);
}

int CUserDataManager::SetChrEquip(int chara_no, CGameDataUsed *item) {
    int slot = {};

    if (item == nullptr) {
        return false;
    }

    CGameData        *game_data = GetGameDataPt();
    short             item_no = item->item_no;
    int               item_type = game_data->GetDataType(item_no);
    CBattleCharaInfo *battle = GetBattleCharaInfo();

    if (chara_no == USER_CHARA_MAX || chara_no == USER_CHARA_MONICA) {
        CHARA_DATA *chara = GetCharaDataPtr(chara_no);
        int         owner = IsItemtypeWhoisEquip(item_no, &slot);

        if (owner == chara_no && 0 <= slot) {
            GameDataSwap(item, &chara->equip[slot], 0);

            if (battle != nullptr) {
                battle->RefreshParamater();
            }

            return true;
        }
    }

    if (chara_no == USER_CHARA_ROBO) {
        ROBO_DATA *ridepod = &robo_data;

        for (int part = 0; part < 4; part++) {
            if (item_type == SearchEquipType(USER_CHARA_ROBO, part)) {
                GameDataSwap(&ridepod->parts[part], item, 0);

                if (battle != nullptr) {
                    battle->RefreshParamater();
                }

                return true;
            }
        }
    }

    return false;
}

int CUserDataManager::SetChrEquip(int chara, int item_no) {
    CGameDataUsed *item = {};

    if (item_no <= 0) {
        return false;
    }

    if ((chara < USER_CHARA_MAX) || (chara > USER_CHARA_ROBO)) {
        return false;
    }

    if (this->SearchEquip(chara, item_no) != nullptr) {
        return false;
    }

    item = this->SearchItemOnItemBrd(item_no, ITEM_BOARD_ALL);

    if (item == nullptr) {
        return false;
    }

    this->SetChrEquip(chara, item);
    return true;
}

int CUserDataManager::SetChrEquipDirect(int chara_no, int item_no) {

    if (item_no <= 0) {
        return false;
    }

    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_ROBO) {
        return false;
    }

    if (SearchEquip(chara_no, item_no) != nullptr) {
        return false;
    }

    CGameDataUsed item;
    CopyGameData(&item, item_no);
    SetChrEquip(chara_no, &item);
    return true;
}

CGameDataUsed *CUserDataManager::SearchEquip(int chara_no, int item_no) {
    CGameDataUsed *found = nullptr;
    int            i = {};

    if (chara_no == USER_CHARA_MAX || chara_no == USER_CHARA_MONICA) {
        CHARA_DATA *chara = GetCharaDataPtr(chara_no);

        for (i = 0; i < 3; i++) {
            if (item_no == chara->active_item[i].item_no) {
                found = &chara->active_item[i];
            }
        }

        for (i = 0; i < 5; i++) {
            if (item_no == chara->equip[i].item_no) {
                found = &chara->equip[i];
            }
        }
    }

    if (chara_no == USER_CHARA_ROBO) {
        ROBO_DATA *robot = &robo_data;

        for (i = 0; i < 3; i++) {
            if (item_no == robot->parts[i].item_no) {
                found = &robot->parts[i];
            }
        }
    }

    return found;
}

std::optional<std::string> CUserDataManager::CharaEquipDataPath(int chara_no, int slot) const {
    if (chara_no < USER_CHARA_MAX || chara_no > USER_CHARA_ROBO) {
        return std::nullopt;
    }
    if (chara_no < USER_CHARA_ROBO) {
        if (slot < 0 || slot > 4) {
            return std::nullopt;
        }
        return chara_data[chara_no].equip[slot].DataPath();
    }
    if (slot < 0 || slot > 3) {
        return std::nullopt;
    }
    return robo_data.parts[slot].DataPath();
}

int CUserDataManager::AddFusionPoint(int group, int member, int points) {
    if (group == USER_CHARA_MAX || group == USER_CHARA_MONICA) {
        if (member == 0 || member == 1) {
            return chara_data[group].equip[member].AddFusionPoint(points);
        }
    }

    return 0;
}

int CUserDataManager::SearchSpaceUsedData() {
    int bag_size = GetNowBagMax(ITEM_BOARD_MAIN);

    for (int i = 0; i < bag_size; i++) {
        if (used_data[i].item_no <= 0) {
            return i;
        }
    }

    return -1;
}

int CUserDataManager::SearchSpaceUsedData(int item_no) {
    int found = -1;
    int bag_size = GetNowBagMax(ITEM_BOARD_MAIN);
    int i = 0;

    while (i < bag_size) {
        if (used_data[i].item_no == item_no && used_data[i].CheckStackRemain() > 0) {
            found = i;
            break;
        }

        i++;
    }

    if (0 <= found) {
        return found;
    }

    return SearchSpaceUsedData();
}

CGameDataUsed *CUserDataManager::SearchSpaceUsedDataPtr() {
    int index = SearchSpaceUsedData();

    if (index < 0) {
        return nullptr;
    }

    return &used_data[index];
}

CGameDataUsed *CUserDataManager::SearchSpaceUsedDataPtr(int item_no) {
    int index = SearchSpaceUsedData(item_no);

    if (index < 0) {
        return nullptr;
    }

    return &used_data[index];
}

int CUserDataManager::SearchActiveItemTableSpace(int chara_no, int item_no) {
    CHARA_DATA *chara = GetCharaDataPtr(chara_no);
    int         i = 0;

    if (chara == nullptr) {
        return -1;
    }

    for (; i < 3; i++) {
        CGameDataUsed *item = &chara->active_item[i];

        if (item->item_no == item_no && item->CheckStackRemain() > 0) {
            return i;
        }
    }

    int j = 0;

    for (; j < 3; j++) {
        if (chara->active_item[j].item_no <= 0) {
            return j;
        }
    }

    return -1;
}

CGameDataUsed *CUserDataManager::SearchItemOnItemBrd(int item_no, int board) {
    CGameDataUsed *item = GetUsedDataPtr(0);
    int            limit = GetNowBagMax(ITEM_BOARD_MAIN);

    if (board != 0) {
        limit = GetNowBagMax(ITEM_BOARD_ALL);
    }

    for (int i = 0; i < limit; i++, item++) {
        if (item_no == item->item_no) {
            return item;
        }
    }

    return nullptr;
}

int CUserDataManager::GetNumStackOverBoard() {
    int            count = 0;
    CGameDataUsed *item = GetUsedDataPtr(GetNowBagMax(ITEM_BOARD_MAIN));

    for (int index = 0; index < GetItemBoardOverNum(); index++, item++) {
        if (item->item_no > 1) {
            count += 1;
        }
    }

    return count;
}

CGameDataUsed *CUserDataManager::SearchAllHaveItem(int item_no) {
    CGameDataUsed *found = SearchItemOnItemBrd(item_no, ITEM_BOARD_ALL);

    if (found == nullptr) {
        for (int chara_no = 0; chara_no < USER_CHARA_ROBO; chara_no++) {
            CHARA_DATA *chara = &chara_data[chara_no];

            for (int slot = 0; slot < 3; slot++) {
                if (item_no == chara->active_item[slot].item_no) {
                    found = &chara->active_item[slot];
                    break;
                }
            }
        }
    }

    return found;
}

int CUserDataManager::FishInAquarium(CGameDataUsed *fish, int tank) {
    CFishAquarium *aquarium = &this->aquarium;

    if ((tank < AQUARIUM_TANK_FIRST) || (tank > AQUARIUM_TANK_BREED)) {
        return false;
    }

    int space = aquarium->SearchAqua1NotUsed(AQUARIUM_TANK_FIRST);

    if ((space < 0) || (fish == nullptr)) {
        return false;
    }

    aquarium->FishIntoAquarium(tank, space, fish);
    fish->Init();
    return true;
}

int CUserDataManager::CheckElectricFish() {
    CFishAquarium *tanks = &aquarium;

    if (tanks == nullptr) {
        return false;
    }

    CGameDataUsed *fish = tanks->GetAquariumFishTop(AQUARIUM_TANK_FIRST);

    for (int i = 0; i < 6; i++) {
        if (fish[i].item_no > 0 && (fish[i].data.fish.flags & BREEDFISH_FLAG_ELECTRIC)) {
            return true;
        }
    }

    return false;
}

int CUserDataManager::GetNumSameItem(int item_no) {
    int         i = {};
    int         bag_size = {};
    int         j = {};
    int         total = {};
    CHARA_DATA *data = {};

    total = 0;
    bag_size = GetNowBagMax(ITEM_BOARD_ALL);

    for (i = 0; i < bag_size; i++) {
        if (item_no == used_data[i].item_no) {
            total += used_data[i].GetNum();
        }

        total += used_data[i].GetGiftBoxSameItemNum(item_no);
    }

    for (i = 0; i < USER_CHARA_ROBO; i++) {
        data = &chara_data[i];

        for (j = 0; j < 3; j++) {
            if (item_no == data->active_item[j].item_no) {
                total += data->active_item[j].GetNum();
            }

            total += data->active_item[j].GetGiftBoxSameItemNum(item_no);
        }

        for (j = 0; j < 5; j++) {
            if (item_no == data->equip[j].item_no) {
                total += 1;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        if (item_no == robo_data.parts[i].item_no) {
            total += 1;
        }
    }

    return total;
}

int CUserDataManager::AddYarikomiMedal(int amount) {
    short *count = &yarikomi_medal;
    *count = *count + amount;

    if (yarikomi_medal < 0) {
        yarikomi_medal = 0;
    }

    if (yarikomi_medal > 999) {
        yarikomi_medal = 999;
    }

    return yarikomi_medal;
}

int CUserDataManager::GetYarikomiMedal() {
    return yarikomi_medal;
}

int CUserDataManager::GetItem(int item_no, int count) {
    int          limit = {};
    int          fit = {};
    int          over = {};
    CDataCommon *common = {};
    std::array   given = {static_cast<float>(item_no), static_cast<float>(count)};

    if (dc2::mods::Fire(dc2::mods::Hook::ItemGet, given, given)) {
        return count;
    }

    item_no = static_cast<int>(given[0]);
    count = static_cast<int>(given[1]);
    fit = GetItemNotOver(item_no, count);
    over = count - fit;
    common = GetCommonItemData(item_no);

    if (common != nullptr && (common->attribute & ITEM_ATTRIBUTE_UNIQUE)) {
        limit = common->max_num;

        if (limit <= GetNumSameItem(item_no)) {
            return 1;
        }
    }

    if (over > 0) {
        GetOverItem(item_no, over);
    }

    return fit;
}

int CUserDataManager::GetItemNotOver(int item_no, int num) {
    CDataCommon *common = GetCommonItemData(item_no);

    if (common == nullptr) {
        return 0;
    }

    if (item_no == ITEM_ID_CORE) {
        int robo_part_no[4] = {ITEM_ID_DRUM_CAN_BODY, ITEM_ID_CANNONBALL_ARM, ITEM_ID_IRON_LEG, ITEM_ID_ENERGY_PACK};

        for (int i = 0; i < 4; i++) {
            CGameDataUsed *part = SearchItemOnItemBrd(robo_part_no[i], ITEM_BOARD_ALL);

            if (part == nullptr) {
                part = SearchItemOnItemBrd(robo_part_no[i], ITEM_BOARD_ALL);
            }

            SetChrEquip(USER_CHARA_ROBO, part);
        }

        JoinPartyMember(USER_CHARA_ROBO);
    }

    DNG_BATTLE_AREA *battle_area = &GetMainScene()->battle_area;

    if (item_no == ITEM_ID_MAP) {
        battle_area->minimap_reveal |= MINIMAP_REVEAL_ROOMS;
        return 1;
    }

    if (item_no == ITEM_ID_MAGIC_CRYSTAL) {
        battle_area->minimap_reveal |= MINIMAP_REVEAL_SYMBOLS;
        return 1;
    }

    if (item_no == ITEM_ID_BADGE_BOX) {
        CMonsterBox *box = &monster_box;

        if (box != nullptr) {
            box->Initialize();
        }
    }

    GetCostume(item_no);

    if (item_no == ITEM_ID_LURE_ROD) {
        GetSaveData()->SetBitFlag(SAVE_FLAG_LURE_ROD, 1);
    }

    int added = 0;
    int owned = GetNumSameItem(item_no);

    if (common->max_num <= owned) {
        if (common->max_num == 1) {
            return 0;
        }
    } else {
        int bag_size = GetNowBagMax(ITEM_BOARD_MAIN);

        for (int n = 0; n < num; n++) {
            int            found = -1;
            CGameDataUsed *slot = GetUsedDataPtr(0);

            for (int i = 0; i < bag_size; i++, slot++) {
                if (item_no == slot->item_no && slot->CheckTypeEnableStack() != 0 && slot->CheckStackRemain() > 0) {
                    found = i;
                    break;
                }
            }

            int            space = SearchSpaceUsedData();
            CGameDataUsed *target = nullptr;

            if (found >= 0) {
                target = GetUsedDataPtr(found);
            } else if (space >= 0) {
                target = GetUsedDataPtr(space);
            }

            if (CopyGameData(target, item_no) != 0) {
                owned++;
                added++;

                if (owned >= common->max_num) {
                    break;
                }
            }
        }
    }

    return added;
}

int CUserDataManager::GetOverItem(int item_no, int count) {
    if (item_no <= 0 || count <= 0) {
        return 0;
    }

    CDataCommon *common = GetCommonItemData(item_no);

    if (common == nullptr) {
        return 0;
    }

    ConvertUsedItemType(common->type);
    int            overflow_start = GetNowBagMax(ITEM_BOARD_MAIN);
    int            overflow_size = GetItemBoardOverNum();
    CGameDataUsed *target = {};
    int            placed = 0;

    if (0 < count) {
        target = nullptr;

        do {
            for (int i = 0; i < overflow_size && target == nullptr; i++) {
                int            slot_item = {};
                CGameDataUsed *slot = {};
                slot = &used_data[overflow_start + i];
                slot_item = slot->item_no;

                if (slot_item == item_no && slot->CheckTypeEnableStack() != 0 &&
                    0 < slot->CheckStackRemain()) {
                    target = slot;
                }

                if (slot_item <= 0 && target == nullptr) {
                    target = slot;
                }
            }

            if (target != nullptr) {
                CopyGameData(target, item_no);
                GetCostume(item_no);
                placed++;
                target = nullptr;

                if (placed < count) {
                    continue;
                }
            }

            break;
        } while (1);
    }

    return 0;
}

int CUserDataManager::CheckItemLimmitOver() {
    CHARA_DATA    *charas = {};
    int            i = {};
    int            owned_no = {};
    int            gift = {};
    CDataCommon   *common = {};
    int            bag_size = {};
    u16            item_count[0x200];
    u16            item_count2[0x200];
    CGameDataUsed *inventory = {};

    memset(item_count, 0, sizeof(item_count));
    memset(item_count2, 0, sizeof(item_count2));
    inventory = GetUsedDataPtr(0);
    bag_size = GetNowBagMax(ITEM_BOARD_ALL);

    for (i = 0; i < bag_size; i++) {
        owned_no = inventory[i].item_no;

        if (0 < owned_no) {
            item_count[owned_no] += inventory[i].GetNum();

            if (0 < inventory[i].GetGiftBoxItemNum()) {
                for (int k = 0; k < 3; k++) {
                    gift = inventory[i].GetGiftBoxItemNo(k);

                    if (gift > 0) {
                        item_count[gift]++;
                    }
                }
            }
        }
    }

    charas = GetCharaDataPtr(USER_CHARA_MAX);

    for (int chara = 0; chara < USER_CHARA_ROBO; chara++) {
        charas += chara;

        for (int slot = 0; slot < 3; slot++) {
            CGameDataUsed *active = &charas->active_item[slot];
            int            active_no = active->item_no;

            if (active_no > 0) {
                item_count[active_no] += active->GetNum();

                if (0 < active->GetGiftBoxItemNum()) {
                    for (int k = 0; k < 3; k++) {
                        gift = active->GetGiftBoxItemNo(k);

                        if (gift > 0) {
                            item_count[gift]++;
                        }
                    }
                }
            }
        }
    }

    for (i = 1; i < 0x200; i++) {
        common = GetCommonItemData(i);

        if (common != nullptr && common->max_num < item_count[i]) {
            return i;
        }
    }

    return 0;
}

/**
 *
 * Removes an item count from a carried item or matching gift box contents.
 *
 */
int DeleteItem_Local(CGameDataUsed *item, int item_no, int count) {
    int removed = {};

    if (item_no <= 0) {
        return 0;
    }

    removed = 0;

    if (item_no == item->item_no) {
        removed += item->DeleteNum(count);
    } else if (item->used_type == USED_ITEM_TYPE_GIFT_BOX) {
        for (int index = 0; index < 3; index++) {
            if (0 < count && item_no == item->GetGiftBoxItemNo(index)) {
                item->SetGiftBoxItem(0, index);
                removed++;
                count--;
            }
        }
    }

    return removed;
}

int CUserDataManager::DeleteItem(int item_no, int count) {
    CGameDataUsed *bag = GetUsedDataPtr(0);

    for (int slot = 149; slot >= 0; slot--) {
        int removed = DeleteItem_Local(&bag[slot], item_no, count);

        if (0 < removed) {
            count -= removed;
        }

        if (!(0 < count)) {
            break;
        }
    }

    for (int chara_no = 0; chara_no < USER_CHARA_ROBO; chara_no++) {
        for (int slot = 0; slot < 3; slot++) {
            int removed = DeleteItem_Local(&chara_data[chara_no].active_item[slot], item_no, count);

            if (0 < removed) {
                count -= removed;
            }

            if (!(0 < count)) {
                break;
            }
        }
    }

    return true;
}

int CUserDataManager::CopyGameData(CGameDataUsed *item, int item_no) {
    unsigned int used_type = {};
    CDataCommon *common = {};

    if (item == nullptr) {
        return false;
    }

    common = GetCommonItemData(item_no);

    if (common == nullptr) {
        return false;
    }

    used_type = ConvertUsedItemType(common->type);

    switch (used_type) {
        case USED_ITEM_TYPE_ITEM:
        case USED_ITEM_TYPE_COSTUME:
            item->CopyDataItem(item_no);
            break;
        case USED_ITEM_TYPE_ATTACH:
            item->CopyDataAttach(item_no);
            break;
        case USED_ITEM_TYPE_WEAPON:
            item->CopyDataWeapon(item_no);
            break;
        case USED_ITEM_TYPE_ROBO_PART:
            item->CopyDataRoboPart(item_no);
            break;
        case USED_ITEM_TYPE_GIFT_BOX:
            item->CopyDataGiftBox(item_no);
            break;
        case USED_ITEM_TYPE_FISH:
            item->CopyDataFish(item_no);
            break;
    }

    return true;
}

int CUserDataManager::AddMoney(int amount) {
    int *total = &money;
    *total = *total + amount;

    if (money < 0) {
        money = 0;
    }

    if (999999 < money) {
        money = 999999;
    }

    return money;
}

void CUserDataManager::SetCostumeBit(unsigned long long bits) {
    costume_bit = bits;
}

unsigned long long CUserDataManager::GetCostumeBit() {
    return costume_bit;
}

void CUserDataManager::GetCostume(int costume_no) {
    COSBIT_INFO *info = GetCosInfo(costume_no);

    if (info != nullptr) {
        costume_bit |= static_cast<s64>(1) << info->bit_no;
    }
}

int CUserDataManager::CountFish() {
    int            count = 0;
    CGameDataUsed *item = used_data;

    for (int i = 0; i < 150; i++, item++) {
        if (item->used_type == USED_ITEM_TYPE_FISH) {
            count++;
        }
    }

    CFishAquarium *tanks = &aquarium;

    for (int i = 0; i < 6; i++) {
        if (0 < tanks->fish_tank[i].item_no) {
            count++;
        }
    }

    return count;
}

void SetEnvUserDataMan(int env) {
    CUserDataManager *manager = GetUserDataMan();

    if (env == USER_DATA_ENV_TOWN) {
        manager->InitCharaChangeMask();
        manager->DisableCharaChange(USER_CHARA_ROBO);
        manager->DisableCharaChange(USER_CHARA_MONSTER);
    }

    if (env == USER_DATA_ENV_DUNGEON) {
        manager->InitCharaChangeMask();
        manager->EnableCharaChange(USER_CHARA_ROBO);
        manager->EnableCharaChange(USER_CHARA_MONSTER);
    }
}

void GetCharaDefaultWeapon(int chara_no, int *weapons) {
    // Gives the default equipment for each language group and human character.
    static short weptbl[2][10] = {
        {0x1, 0x16, 0x6f, 0x75, 0x102, 0x29, 0x5b, 0x7b, 0x81, 0x107},
        {0x1, 0x16, 0x6f, 0x75, 0x104, 0x29, 0x5b, 0x7b, 0x81, 0x107},
    };

    int language = LanguageCode;

    if (language > 1) {
        language = 1;
    }

    int    base = chara_no * 5;
    short *table = weptbl[language];

    for (int i = 0; i < 5; i++) {
        weapons[i] = table[base + i];
    }

    weapons[5] = -1;
}

void LanguageEquipChange() {
    CUserDataManager *manager = GetUserDataMan();
    int               weapons[6];

    if (manager != nullptr) {
        for (int chara_no = 0; chara_no < USER_CHARA_ROBO; chara_no++) {
            GetCharaDefaultWeapon(chara_no, weapons);

            for (int slot = 0; slot < 5; slot++) {
                manager->SetChrEquipDirect(chara_no, weapons[slot]);
            }
        }

        manager->SetRoboName(manager->GetRoboNameDefault());
    }
}

void CheckEquipChange(int chara_no) {
    int weapons[6];

    if (chara_no == USER_CHARA_MONICA) {
        CHARA_DATA *chara = GetUserDataMan()->GetCharaDataPtr(USER_CHARA_MONICA);

        if (chara != nullptr) {
            GetCharaDefaultWeapon(USER_CHARA_MONICA, weapons);
            GetUserDataMan()->SetChrEquipDirect(USER_CHARA_MONICA, weapons[0]);

            if (static_cast<s8>(chara->keep_costume_on_equip_change) == 0) {
                GetUserDataMan()->SetChrEquipDirect(USER_CHARA_MONICA, weapons[2]);
                GetUserDataMan()->SetChrEquipDirect(USER_CHARA_MONICA, weapons[3]);
                GetUserDataMan()->SetChrEquipDirect(USER_CHARA_MONICA, weapons[4]);
            }

            chara->keep_costume_on_equip_change = 0;
        }
    }
}

void CBattleCharaInfo::Initialize() {
    memset(this, 0, sizeof(*this));
    chr_no = USER_CHARA_MAX;
    chara_type = -1;
    chara_data.any = nullptr;
    chara_data.any = nullptr;
    hp = nullptr;
    equip = nullptr;
    hp_change_step = 0;
    disp_hp_max = -1.0f;
    disp_hp = -1.0f;
}

CGameDataUsed *CBattleCharaInfo::GetEquipTablePtr(int slot) {
    if (slot < 0 || slot > 3) {
        return nullptr;
    }

    return &equip[slot];
}

void CBattleCharaInfo::SetChrNo(int new_chara_no) {
    CUserDataManager *manager = GetUserDataMan();

    if (chr_no != new_chara_no) {
        ClearMagicSwordPow();
    }

    chr_no = new_chara_no;
    user_mons_id = 0;

    if (USER_CHARA_MAX <= chr_no && chr_no < USER_CHARA_ROBO) {
        chara_type = BATTLE_CHARA_HUMAN;
        chara_data.human = manager->GetCharaDataPtr(chr_no);
        active_item = chara_data.human->active_item;
        equip = chara_data.human->equip;
        hp = &chara_data.human->hp;
        disp_hp = hp->now;
        disp_hp_max = hp->max;
        prev_hp = hp->now;
        prev_hp_max = hp->max;
    } else if (chr_no == USER_CHARA_ROBO) {
        chara_type = BATTLE_CHARA_ROBO;
        chara_data.robo = &manager->robo_data;
        active_item = nullptr;
        equip = &chara_data.robo->parts[ROBO_PART_ARM];
        hp = &chara_data.robo->hp;
        disp_hp = hp->now;
        disp_hp_max = hp->max;
        prev_hp = hp->now;
        prev_hp_max = hp->max;
    } else if (chr_no == USER_CHARA_MONSTER) {
        chara_type = BATTLE_CHARA_MONSTER;
        int monster_id = GetMonsterID();
        chara_data.monster = manager->GetMonsterBajjiDataPtrMosId(monster_id);
        int               base = 0;
        BASE_MONSTER_TBL *info = GetMonsterBaseInfo(monster_id);

        if (info != nullptr) {
            base = info->user_mons_id;
        }

        user_mons_id = base;
        active_item = nullptr;
        equip = nullptr;
        hp = &manager->GetCharaDataPtr(USER_CHARA_MONICA)->hp;
        disp_hp = hp->now;
        disp_hp_max = hp->max;
        prev_hp = hp->now;
        prev_hp_max = hp->max;
    }

    poison_count = 0;
    BattleParamater_TimeBand = 0;
    RefreshParamater();
}

int CBattleCharaInfo::GetMonsterID() {
    CUserDataManager *manager = GetUserDataMan();

    if (manager != nullptr) {
        return manager->monster_id;
    }

    return 0;
}

int CBattleCharaInfo::GetNowNPC() {
    return now_npc;
}

int CBattleCharaInfo::UseNPCPoint(int unused) {
    int npc_no = now_npc;

    if (npc_no <= 0) {
        return false;
    }

    if (GetUserDataMan()->GetPartyCharaInfo(npc_no) == nullptr) {
        return false;
    }

    if (GetPartyNPCData(now_npc) == nullptr) {
        return false;
    }

    if (now_npc == 10) {
        if (GetMainScene()->battle_area.floor_status & DNG_FLOOR_DISABLE_ITEMS) {
            return false;
        }

        if (1.0f <= hp->GetRate()) {
            return false;
        }

        if (GetUserDataMan()->UseNpcAbility(10, 3, 1) != 0) {
            hp->AddRate(0.05f);
            return true;
        }
    }

    return false;
}

CGameDataUsed *CBattleCharaInfo::GetActiveItemInfo(int index) {
    CGameDataUsed *table = active_item;
    CGameDataUsed *item = nullptr;

    if (table != nullptr) {
        item = &table[index];
    }

    return item;
}

int CBattleCharaInfo::UseActiveItem(CGameDataUsed *item) {

    int item_no = {};

    if (item == nullptr) {
        return false;
    }

    item_no = item->item_no;
    CItemUseTarget target;
    target.SetPtr(ITEM_USE_TARGET_CHARA, chara_data.any);

    if (item_no == ITEM_ID_MELEE_REPAIR) {
        target.SetPtr(ITEM_USE_TARGET_ITEM, GetEquipTablePtr(0));
    }

    if (item_no == ITEM_ID_GUN_REPAIR || item_no == ITEM_ID_MAGIC_REPAIR) {
        target.SetPtr(ITEM_USE_TARGET_ITEM, GetEquipTablePtr(1));
    }

    return MenuUseItemCheckFunc(item, &target, 1);
}

u32 CBattleCharaInfo::GetSpecialStatus(int slot) {
    if (chara_type == BATTLE_CHARA_HUMAN) {
        if (slot == 0 || slot == 1) {

            return weapon_param[slot].special;
        }
    }

    return 0;
}

int CBattleCharaInfo::GetPalletNo(int slot) {
    if (chara_type == BATTLE_CHARA_HUMAN) {
        if (slot == 0 || slot == 1) {

            return weapon_param[slot].pallet_no;
        }
    }

    return -1;
}

void CBattleCharaInfo::RefreshParamater() {
    if (chara_data.any != nullptr) {
    } else if (chara_data.any == nullptr) {
        return;
    }

    memset(weapon_param, 0, 0x40);
    BATTLE_WEAPON_PARAM *param = weapon_param;
    CUserDataManager    *user_data = GetUserDataMan();
    now_npc = 0;

    if (user_data != nullptr) {
        now_npc = user_data->NowPartyCharaID();
    }

    CScene        *scene = GetMainScene();
    CGameDataUsed *equipment = equip;

    if (chara_type == BATTLE_CHARA_HUMAN) {
        float weapon_rate[2] = {1.0f, 1.0f};
        short status[10];

        if (chara_data.human->status_attr & CHARA_STATUS_POWER) {
            weapon_rate[0] = 1.5f;
            weapon_rate[1] = 1.5f;
        }

        defence = chara_data.human->defence;
        int i = 0;

        while (i < 2) {
            WEAPON_USED   *weapon0 = &equipment[i].data.weapon;
            WEAPON_USED   *weapon = weapon0;
            CGameDataUsed *item = &equipment[i];
            float          now = {};
            item->GetStatusParam(status, now = scene->time);
            param->status[WEAPON_STAT_ATTACK] = fptosi(static_cast<float>(status[WEAPON_STAT_ATTACK]) * weapon_rate[i]);
            param->status[WEAPON_STAT_DURABILITY] = status[WEAPON_STAT_DURABILITY];
            param->status[2] = status[2];
            param->status[3] = status[3];
            param->status[4] = status[4];
            param->status[5] = status[5];
            param->status[6] = status[6];
            param->status[7] = status[7];
            param->status[8] = status[8];
            param->status[9] = status[9];
            param->special = weapon->special;
            param->pallet_no = item->GetPalletColor();
            i++;
            param++;
        }
    } else if (chara_type == BATTLE_CHARA_ROBO) {
        int capacity = {};
        robo_hp_drain = 0.006f * (static_cast<float>(CheckNowRoboUseCapacity(chara_data.robo, &capacity)) / static_cast<float>(capacity));
        ROBOPART_USED *part = &equipment->data.robopart;
        defence = chara_data.robo->GetDefenceVol();

        for (int i = 0; i < 2; i++) {
            param->status[WEAPON_STAT_ATTACK] = part->status[WEAPON_STAT_ATTACK];
            param->status[WEAPON_STAT_DURABILITY] = part->status[WEAPON_STAT_DURABILITY];
            param->status[2] = part->status[2];
            param->status[3] = part->status[3];
            param->status[4] = part->status[4];
            param->status[5] = part->status[5];
            param->status[6] = part->status[6];
            param->status[7] = part->status[7];
            param->status[8] = part->status[8];
            param->status[9] = part->status[9];
            param++;
        }
    } else if (chara_type == BATTLE_CHARA_MONSTER) {
        monster_hp_drain = 0.005f;

        if (user_data->monster_box.IsChange(0xC) != 0) {
            monster_hp_drain = 0.0025f;
        }

        float monster_rate = 1.0f;

        if (user_data->monster_box.IsChange(0xB) != 0) {
            monster_rate = 1.25f;
        }

        param->status[WEAPON_STAT_ATTACK] = fptosi(monster_rate * static_cast<float>(chara_data.monster->GetAttackVol(-1)));
        param->status[WEAPON_STAT_DURABILITY] = fptosi(monster_rate * static_cast<float>(chara_data.monster->GetAttackVol(-1)));
        defence = fptosi(monster_rate * static_cast<float>(chara_data.monster->GetDefenceVol(-1)));
        param->status[2] = 0;
        param->status[3] = 0;
        param->status[4] = 0;
        param->status[5] = 0;
        param->status[6] = 0;
        param->status[7] = 0;
        param->status[8] = 0;
        param->status[9] = 0;
    }

    if (scene != nullptr) {
        float time = scene->time;
        BattleParamater_TimeBand = GetTimeBand(time);
    }
}

COMMON_GAGE *CBattleCharaInfo::GetNowAccessWHp(int slot) {
    COMMON_GAGE *gage = nullptr;
    short        current_mode = chara_type;

    if (current_mode == BATTLE_CHARA_HUMAN) {
        CGameDataUsed *table = equip;

        if (table == nullptr) {
            return gage;
        }

        gage = &table[slot].data.weapon.whp;
    } else if (current_mode == BATTLE_CHARA_ROBO) {
        gage = (COMMON_GAGE *) ((u8 *) equip + offsetof(CGameDataUsed, data)) + 1;
    } else if (current_mode == BATTLE_CHARA_MONSTER) {
        gage = &chara_data.monster->hp;
    }

    return gage;
}

COMMON_GAGE *CBattleCharaInfo::GetNowAccessAbs(int slot) {
    COMMON_GAGE *gage = nullptr;
    short        current_mode = chara_type;

    if (current_mode == BATTLE_CHARA_HUMAN) {
        u8 *table = (u8 *) equip;

        if (table == nullptr) {
            return gage;
        }

        gage = (COMMON_GAGE *) (table + slot * sizeof(CGameDataUsed) + offsetof(CGameDataUsed, data)) + 1;
    } else if (current_mode == BATTLE_CHARA_ROBO) {
        gage = &chara_data.robo->abs;
    } else if (current_mode == BATTLE_CHARA_MONSTER) {
        gage = &chara_data.monster->abs;
    }

    return gage;
}

float CBattleCharaInfo::AddWhp(int slot, float amount) {
    COMMON_GAGE *gage = GetNowAccessWHp(slot);

    if (gage == nullptr) {
        return 0.0f;
    }

    gage->AddPoint(amount);

    if (gage->max != 0.0f) {
        return gage->GetRate();
    }

    return 0.0f;
}

void CBattleCharaInfo::GetNowWhp(int slot, int *out) {
    COMMON_GAGE *gage = GetNowAccessWHp(slot);

    if (gage != nullptr) {
        out[0] = GetDispVolumeForFloat(gage->now);
        out[1] = fptosi(gage->max);
    }
}

int CBattleCharaInfo::GetWhpNowVol(int slot) {
    COMMON_GAGE *gage = GetNowAccessWHp(slot);

    if (gage != nullptr) {
        return GetDispVolumeForFloat(gage->now);
    }

    return 0;
}

void CBattleCharaInfo::SetMagicSwordPow(int elem, int power) {
    if (magic_sword_elem != elem) {
        ClearMagicSwordPow();
    }

    if (elem < 0 || elem > 3) {
        return;
    }

    if (chr_no != USER_CHARA_MONICA) {
        return;
    }

    int counter_max = GetMagicSwordCounterMax();

    if (magic_sword_num < counter_max && power > 0) {
        magic_sword_elem = elem;
        magic_sword_pow[magic_sword_num] = power;
        magic_sword_num = magic_sword_num + 1;
    }
}

int CBattleCharaInfo::GetMagicSwordElem() {
    short element = -1;

    if (!(chr_no == USER_CHARA_MONICA)) {
        return element;
    }

    element = magic_sword_elem;
    return element;
}

int CBattleCharaInfo::GetMagicSwordPow() {
    int total = 0;

    for (int i = 0; i < magic_sword_num; i++) {
        total += magic_sword_pow[i];
    }

    if (chr_no == USER_CHARA_MONICA) {
        return total;
    }

    return 0;
}

int CBattleCharaInfo::GetMagicSwordCounterNow() {
    if (chr_no != USER_CHARA_MONICA) {
        return 0;
    }

    return magic_sword_num;
}

int CBattleCharaInfo::GetMagicSwordCounterMax() {
    CGameDataUsed *weapon = equip;

    if (weapon == nullptr) {
        return 0;
    }

    if (chr_no != USER_CHARA_MONICA) {
        return 0;
    }

    if (weapon == nullptr) {
        return 0;
    }

    short power = weapon->data.weapon.status[WEAPON_STAT_DURABILITY];

    if (power < 32) {
        return 0;
    }

    int max_charges = (power - 32) / 16 + 3;

    if (max_charges > 7) {
        max_charges = 7;
    }

    return max_charges;
}

void CBattleCharaInfo::ClearMagicSwordPow() {
    magic_sword_elem = -1;
    magic_sword_num = 0;

    for (int i = 0; i < 7; i++) {
        magic_sword_pow[i] = 0;
    }
}

int CBattleCharaInfo::AddAbsRate(int slot, float rate, int *leveled_up) {
    if (equip == nullptr) {
        return false;
    }

    COMMON_GAGE *gage = GetNowAccessAbs(slot);

    if (gage == nullptr || chara_type == BATTLE_CHARA_ROBO) {
        return false;
    }

    gage->now += gage->max * rate;

    if (gage->now < 1.0f) {
        gage->now = 0.0f;
    }

    if (gage->max <= gage->now) {
        gage->now = gage->max;
    }

    int leveled = LevelUpWeapon(&equip[slot]);

    if (leveled_up != nullptr && leveled != 0) {
        *leveled_up = true;
    }

    return leveled;
}

void CBattleCharaInfo::GetNowAbs(int slot, int *out) {
    COMMON_GAGE *gage = GetNowAccessAbs(slot);

    if (gage != nullptr) {
        out[0] = GetDispVolumeForFloat(gage->now);
        out[1] = fptosi(gage->max);
    }
}

int CBattleCharaInfo::LevelUpWeapon(CGameDataUsed *weapon) {
    if (chara_type == BATTLE_CHARA_HUMAN) {
        if (weapon->IsLevelUp() == 0) {
            return false;
        }

        weapon->LevelUp();
        RefreshParamater();
        return true;
    }

    return false;
}

short CBattleCharaInfo::GetDefenceVol() {
    return defence;
}

float CBattleCharaInfo::AddHp_Point(float point, float frames) {
    if (hp == nullptr) {
        return 0.0f;
    }

    hp_change_frames = frames;

    if (frames <= 1.0f) {
        hp_change_step = point;
    } else {
        hp_change_step = point / frames;
    }

    prev_hp = hp->now;
    float now = hp->now;
    disp_hp = now;
    hp->now = now + point;

    if (hp->now <= 0.0f) {
        hp->now = 0.0f;
    }

    if (hp->max <= hp->now) {
        hp->now = hp->max;
    }

    if (hp->max == 0.0f) {
        return 0.0f;
    }

    return hp->now / hp->max;
}

float CBattleCharaInfo::AddHp_Rate(float rate, int kind, float frames) {
    if (hp == nullptr) {
        return 0.0f;
    }

    hp_change_frames = frames;
    prev_hp = hp->now;
    disp_hp = hp->now;

    switch (kind) {
        case HP_RATE_OF_MAX:
        case HP_RATE_OF_MAX_KEEP_ONE:
            hp->now += hp->max * rate;

            if (kind == HP_RATE_OF_MAX_KEEP_ONE) {
                if (hp->now <= 1.0f) {
                    hp->now = 1.0f;
                }
            }

            break;
        case HP_RATE_OF_NOW:
        case HP_RATE_OF_NOW_KEEP_ONE: {
            float now = hp->now;
            hp->now = now + now * rate;

            if (kind == HP_RATE_OF_NOW_KEEP_ONE) {
                if (hp->now < 1.0f) {
                    hp->now = 1.0f;
                }
            }

            break;
        }
    }

    hp->now = static_cast<float>(GetDispVolumeForFloat(hp->now));

    if (hp->now < 0.0f) {
        hp->now = 0.0f;
    }

    if (hp->max < hp->now) {
        hp->now = hp->max;
    }

    float diff = hp->now - prev_hp;

    if (hp_change_frames <= 1.0f) {
        hp_change_step = diff;
    } else {
        hp_change_step = diff / hp_change_frames;
    }

    return hp->GetRate();
}

void CBattleCharaInfo::SetHpRate(float rate) {
    COMMON_GAGE *gage = hp;

    if (gage != nullptr) {
        gage->SetFillRate(rate);
    }
}

int CBattleCharaInfo::GetMaxHp_i() {
    COMMON_GAGE *gage = hp;

    if (gage != nullptr) {
        return fptosi(gage->max);
    }

    return 0;
}

int CBattleCharaInfo::GetNowHp_i() {
    COMMON_GAGE *gage = hp;

    if (gage != nullptr) {
        return GetDispVolumeForFloat(gage->now);
    }

    return 0;
}

int CBattleCharaInfo::SetAttr(int attr, int mode) {
    CUserDataManager *manager = GetUserDataMan();
    int               result = 0;

    if (manager != nullptr) {
        manager->SetCharaStatusAttirbute(chr_no, attr, mode);
        result = manager->GetCharaStatusAttirbute(chr_no);
    }

    return result;
}

int CBattleCharaInfo::SetAttrVol(int attr, int value) {
    CUserDataManager *manager = GetUserDataMan();
    int               result = 0;

    if (manager != nullptr) {
        manager->SetCharaStatusAttirbuteVol(chr_no, attr, value);
        result = manager->GetCharaStatusAttirbute(chr_no);
    }

    return result;
}

int CBattleCharaInfo::GetAttr() {
    CUserDataManager *manager = GetUserDataMan();

    if (manager != nullptr) {
        return manager->GetCharaStatusAttirbute(chr_no);
    }

    return 0;
}

void CBattleCharaInfo::ForceSet() {
    COMMON_GAGE *gage = hp;

    if (gage != nullptr) {
        float point = gage->now;

        if (disp_hp != point) {
            disp_hp = point;
            prev_hp = -1.0f;
            hp_change_step = 0;
        }
    }
}

int GetRandomCircleTrapID(int kind) {
    // Lists the trap choices for the first random-circle kind.
    static signed char tbl1[4] = {RANDOM_CIRCLE_ABS_BONUS, RANDOM_CIRCLE_HEAL, RANDOM_CIRCLE_REPAIR, RANDOM_CIRCLE_UNK_4};
    // Lists the trap choices for the second random-circle kind.
    static signed char tbl2[2] = {RANDOM_CIRCLE_HALVE_HP, RANDOM_CIRCLE_WEAPON_DAMAGE};

    int roll = {};
    int chara_no = GetBattleCharaInfo()->chr_no;
    roll = rand();
    int trap = {};
    srand(roll);
    trap = RANDOM_CIRCLE_NONE;

    if (kind == 0) {
        trap = tbl1[roll % 3];
    }

    if (kind == 1) {
        trap = tbl2[roll % 2];

        if (trap == RANDOM_CIRCLE_WEAPON_DAMAGE) {
            trap = (GetRandI(11) + GetRandI(21)) % 2 + RANDOM_CIRCLE_MAX_SUB_WHP;

            if (chara_no == USER_CHARA_MONICA) {
                trap += 2;
            }
        }
    }

    if (chara_no == USER_CHARA_ROBO) {
        trap = RANDOM_CIRCLE_NONE_ROBO;
    }

    if (chara_no == USER_CHARA_MONSTER && trap != RANDOM_CIRCLE_UNK_4 && trap != RANDOM_CIRCLE_UNK_12) {
        trap = RANDOM_CIRCLE_NONE_MONSTER;
    }

    return trap;
}

int SetRandamCircleStatus(int trap, float &amount_out) {
    if (trap <= RANDOM_CIRCLE_NONE) {
        return false;
    }

    CBattleCharaInfo *battle = GetBattleCharaInfo();
    int               applied = {};

    if (trap == RANDOM_CIRCLE_REPAIR) {
        CUserDataManager *manager = GetUserDataMan();

        if (manager != nullptr) {
            CHARA_DATA *max = manager->GetCharaDataPtr(USER_CHARA_MAX);
            max->equip[CHARA_EQUIP_MELEE].Repair(999);
            max->equip[CHARA_EQUIP_SUB].Repair(999);
            CHARA_DATA *monica = manager->GetCharaDataPtr(USER_CHARA_MONICA);
            monica->equip[CHARA_EQUIP_MELEE].Repair(999);
            monica->equip[CHARA_EQUIP_SUB].Repair(999);
            return true;
        }
    }

    applied = false;

    if (trap == RANDOM_CIRCLE_ABS_BONUS) {
        amount_out = 0.1f * battle->GetNowAccessAbs(0)->max + 0.1f * battle->GetNowAccessAbs(1)->max;
    }

    if (trap == RANDOM_CIRCLE_HEAL) {
        battle->AddHp_Rate(1.0f, HP_RATE_OF_MAX, 0.0f);
        battle->SetAttr(CHARA_STATUS_ALL & ~CHARA_STATUS_POWER, CHARA_STATUS_ATTR_MODE_CLEAR);
        applied = true;
    }

    if (trap == RANDOM_CIRCLE_POISON) {
        battle->SetAttr(CHARA_STATUS_POISON, CHARA_STATUS_ATTR_MODE_ADD);
        applied = true;
    }

    if (trap == RANDOM_CIRCLE_HALVE_HP) {
        float rate = static_cast<float>(-0.5);
        battle->AddHp_Rate(rate, HP_RATE_OF_NOW_KEEP_ONE, 0.0f);
        applied = true;
    }

    if (trap == RANDOM_CIRCLE_MAX_MAIN_WHP || trap == RANDOM_CIRCLE_MONICA_MAIN_WHP) {
        COMMON_GAGE *gage = battle->GetNowAccessWHp(0);
        applied = true;
        gage->now *= 0.5f;
    }

    if (trap == RANDOM_CIRCLE_MAX_SUB_WHP || trap == RANDOM_CIRCLE_MONICA_SUB_WHP) {
        COMMON_GAGE *gage = battle->GetNowAccessWHp(1);
        gage->now *= 0.5f;
        applied = true;
    }

    return applied;
}

int CBattleCharaInfo::StatusParamStep(int *poison_damage) {
    int result = {};
    int attr = {};

    if (hp == nullptr) {
        return 0;
    }

    GetUserDataMan()->GetCharaDataPtr(USER_CHARA_MONICA);
    result = 0;
    attr = GetAttr();

    if (poison_damage != nullptr) {
        *poison_damage = 0;
    }

    if ((weapon_param[0].special & WEAPON_SPECIAL_REGENERATE_HP) || (weapon_param[1].special & WEAPON_SPECIAL_REGENERATE_HP)) {
        regen_count++;

        if (regen_count >= PAL_TIMING(125, 150)) {
            hp->AddPoint(1.0f);
            regen_count = 0;
        }
    }

    if (attr & CHARA_STATUS_POISON) {
        poison_count++;

        if (poison_count >= PAL_TIMING(100, 120)) {
            COMMON_GAGE *gauge = hp;
            float        poison_rate = 0.02f * gauge->max;

            if (!(gauge->now <= 1.0f)) {
                float damage = static_cast<float>(GetDispVolumeForFloat(poison_rate));
                float now = hp->now - damage;

                if (now < 1.0f) {
                    damage = hp->now - 1.0f;
                    now = 1.0f;

                    if (0.0f < damage && damage <= 1.0f) {
                        damage = 1.0f;
                    }
                }

                hp->now = now;
                result = attr;
                poison_count = 0;

                if (poison_damage != nullptr) {
                    *poison_damage = static_cast<int>(damage);
                }
            }
        }
    }

    if (attr & CHARA_STATUS_POWER) {
        if (chara_type == BATTLE_CHARA_HUMAN) {
            chara_data.human->status_time[0]--;

            if (chara_data.human->status_time[0] <= 0) {
                SetAttr(CHARA_STATUS_POWER, CHARA_STATUS_ATTR_MODE_CLEAR);
                chara_data.human->status_time[0] = 0;
                RefreshParamater();
            }
        } else if (chara_type == BATTLE_CHARA_MONSTER) {
            if (chara_data.monster != nullptr) {
                chara_data.monster->power_time--;

                if (chara_data.monster->power_time <= 0) {
                    SetAttr(CHARA_STATUS_POWER, CHARA_STATUS_ATTR_MODE_CLEAR);
                    chara_data.monster->power_time = 0;
                    RefreshParamater();
                }
            }
        }
    }

    if (attr & CHARA_STATUS_SLOW) {
        if (chara_type == BATTLE_CHARA_HUMAN) {
            chara_data.human->status_time[1]--;

            if (chara_data.human->status_time[1] <= 0) {
                SetAttr(CHARA_STATUS_SLOW, CHARA_STATUS_ATTR_MODE_CLEAR);
            }
        } else if (chara_type == BATTLE_CHARA_ROBO) {
            chara_data.robo->status_time[0]--;

            if (chara_data.robo->status_time[0] <= 0) {
                SetAttr(CHARA_STATUS_SLOW, CHARA_STATUS_ATTR_MODE_CLEAR);
            }
        }
    }

    if (attr & CHARA_STATUS_STOP) {
        if (chara_type == BATTLE_CHARA_HUMAN) {
            chara_data.human->status_time[2]--;

            if (chara_data.human->status_time[2] <= 0) {
                SetAttr(CHARA_STATUS_STOP, CHARA_STATUS_ATTR_MODE_CLEAR);
            }
        } else if (chara_type == BATTLE_CHARA_ROBO) {
            chara_data.robo->status_time[1]--;

            if (chara_data.robo->status_time[1] <= 0) {
                SetAttr(CHARA_STATUS_STOP, CHARA_STATUS_ATTR_MODE_CLEAR);
            }
        }
    }

    if (attr & CHARA_STATUS_STONE) {
        if (chara_type == BATTLE_CHARA_HUMAN) {
            chara_data.human->status_time[3]--;

            if (chara_data.human->status_time[3] <= 0) {
                SetAttr(CHARA_STATUS_STONE, CHARA_STATUS_ATTR_MODE_CLEAR);
            }
        }
    }

    return result;
}

void CBattleCharaInfo::Step() {
    if (hp != nullptr) {
        if (disp_hp < 0.0f) {
            return;
        }

        switch (chr_no) {
            case USER_CHARA_MONICA:
                if (equip->item_no == ITEM_ID_LAMBS_SWORD) {
                    CScene *scene = GetMainScene();

                    if (scene != nullptr && BattleParamater_TimeBand != GetTimeBand(scene->time)) {
                        RefreshParamater();
                    }
                }

                break;
            case USER_CHARA_ROBO:
                hp->now -= robo_hp_drain;
                disp_hp -= robo_hp_drain;

                if (hp->now <= 0.0f) {
                    hp->now = 0.0f;
                    disp_hp = 0.0f;
                }

                break;
            case USER_CHARA_MONSTER:
                chara_data.monster->hp.now -= monster_hp_drain;

                if (chara_data.monster->hp.now <= 0.0f) {
                    chara_data.monster->hp.now = 0.0f;
                }

                break;
        }

        if (disp_hp == hp->now) {
            hp_change_step = 0.0f;
            prev_hp = hp->now;
        } else if (hp_change_step == 0.0f) {
            disp_hp = hp->now;
        } else {
            int step = static_cast<int>(hp_change_step);

            if (step == 0) {
                if (hp_change_step < 0.0f) {
                    step--;
                } else {
                    step++;
                }
            }

            disp_hp += step;

            if (disp_hp < 0.0f) {
                disp_hp = 0.0f;
            } else if (disp_hp > hp->max) {
                disp_hp = hp->max;
            }
        }

        if (hp->now <= 0.0f) {
            SetAttr(CHARA_STATUS_ALL, CHARA_STATUS_ATTR_MODE_CLEAR);
        }
    }
}

CBattleCharaInfo *GetBattleCharaInfo() {
    return &BattleParamater;
}

void ConvertItemAttrToCharaAttr(int attr, int *add, int *cure) {
    int add_attr = 0;
    int cure_attr = 0;

    if (attr & ITEM_USE_FLAG_ADD_POISON) {
        add_attr |= CHARA_STATUS_POISON;
    }

    if (attr & ITEM_USE_FLAG_ADD_SLOW) {
        add_attr |= CHARA_STATUS_SLOW;
    }

    if (attr & ITEM_USE_FLAG_ADD_CURSE) {
        add_attr |= CHARA_STATUS_CURSE;
    }

    if (attr & ITEM_USE_FLAG_ADD_STOP) {
        add_attr |= CHARA_STATUS_STOP;
    }

    if (attr & ITEM_USE_FLAG_ADD_POWER) {
        add_attr |= CHARA_STATUS_POWER;
    }

    if (attr & ITEM_USE_FLAG_ADD_STONE) {
        add_attr |= CHARA_STATUS_STONE;
    }

    if (attr & ITEM_USE_FLAG_ADD_DRY) {
        add_attr |= CHARA_STATUS_DRY;
    }

    if (attr & ITEM_USE_FLAG_CURE_POISON) {
        cure_attr |= CHARA_STATUS_POISON;
    }

    if (attr & ITEM_USE_FLAG_CURE_SLOW) {
        cure_attr |= CHARA_STATUS_SLOW;
    }

    if (attr & ITEM_USE_FLAG_CURE_CURSE) {
        cure_attr |= CHARA_STATUS_CURSE;
    }

    if (attr & ITEM_USE_FLAG_CURE_STOP) {
        cure_attr |= CHARA_STATUS_STOP;
    }

    if (attr & ITEM_USE_FLAG_CURE_STONE) {
        cure_attr |= CHARA_STATUS_STONE;
    }

    if (attr & ITEM_USE_FLAG_CURE_DRY) {
        cure_attr |= CHARA_STATUS_DRY;
    }

    if (add != nullptr) {
        *add = add_attr;
    }

    if (cure != nullptr) {
        *cure = cure_attr;
    }
}

int CheckBadStatus(int attr) {
    if ((attr & CHARA_STATUS_POISON) || (attr & CHARA_STATUS_SLOW) ||
        (attr & CHARA_STATUS_CURSE) || (attr & CHARA_STATUS_STOP) ||
        (attr & CHARA_STATUS_STONE) || (attr & CHARA_STATUS_DRY)) {
        return true;
    }

    return false;
}

unsigned int CheckWeaponAttribute(unsigned int mask_a, unsigned int mask_b) {
    // Pairs weapon abilities that cancel one another when combined.
    static unsigned int at_table[14] = {
        0x2,
        0x1,
        0,
        0,
        0,
        0x40,
        0x20,
        0x100,
        0x80,
        0x400,
        0x200,
        0,
        0,
        0,
    };

    int bit = 0;

    do {
        const unsigned int &pair = at_table[bit];
        unsigned int        mask = 1 << bit;

        if (pair != 0 && (mask_a & mask) && (mask_b & pair)) {
            mask_a &= ~mask;
            mask_b &= ~pair;
        }

        bit++;
    } while (bit < 12);

    mask_a |= mask_b;
    return mask_a;
}

int CheckBuildUpMonsterCondition(CDataWeapon *weapon) {
    int ok = {};
    int i = {};

    if (weapon == nullptr) {
        return true;
    }

    if (GetSaveData() == nullptr) {
        return true;
    }

    ok = true;

    for (i = 0; i < 3; i++) {
        short monster = weapon->buildup_monster[i];

        if (0 <= monster && KillMonsterCount(monster, 0) <= 0) {
            ok = false;
        }
    }

    return ok;
}

int KillMonsterCount(int monster, int amount) {
    CSaveData    *save = GetSaveData();
    CMonsterBook *book = {};

    if (save == nullptr) {
        return 0;
    }

    book = (&save->monster_book);

    if (book != nullptr) {
        return book->CountKill(monster, amount);
    }

    return 0;
}

int SearchEquipType(int category, int slot) {
    // Gives the item type accepted by each human or ridepod equipment slot.
    static signed char equip_type_tbl[3][5] = {
        {ITEM_DATA_MAX_MELEE,    ITEM_DATA_MAX_GUN,      ITEM_DATA_MAX_HAT,          ITEM_DATA_MAX_SHOES,    ITEM_DATA_MAX_CLOTHES   },
        {ITEM_DATA_MONICA_MELEE, ITEM_DATA_MONICA_MAGIC, ITEM_DATA_MONICA_ACCESSORY, ITEM_DATA_MONICA_BOOTS, ITEM_DATA_MONICA_CLOTHES},
        {ITEM_DATA_ROBO_ARM,     ITEM_DATA_ROBO_BODY,    ITEM_DATA_ROBO_ENERGY_PACK, ITEM_DATA_ROBO_LEG,     ITEM_DATA_NONE          },
    };

    if (category < USER_CHARA_MAX || category > USER_CHARA_ROBO) {
        return 0;
    }

    if (category < USER_CHARA_MAX || category >= USER_CHARA_MONSTER || slot < 0 || slot >= 5) {
        return 0;
    }

    return equip_type_tbl[category][slot];
}

int IsItemtypeWhoisEquip(int item_no, int *out_slot) {
    int type = GetItemDataType(item_no);
    int category = -1;
    int found_slot = -1;
    int c = {};
    int s = {};

    for (c = 0; c <= USER_CHARA_ROBO; c++) {
        for (s = 0; s < 5; s++) {
            if (type == SearchEquipType(c, s)) {
                found_slot = s;
                category = c;
                break;
            }
        }
    }

    if (out_slot != nullptr) {
        *out_slot = found_slot;
    }

    return category;
}

int IsCheckParty(int chara_no) {
    int party = GetUserDataMan()->GetNowPartyMember();
    return (party & (1 << chara_no)) != 0;
}

char *GetAquariumFish0(int slot) {
    CFishAquarium *aquarium = GetAquariumData();

    if (aquarium == nullptr) {
        return nullptr;
    }

    if (slot < 0 || slot >= 6) {
        return nullptr;
    }

    if (0 < aquarium->fish_tank[slot].item_no) {
        return aquarium->fish_tank[slot].GetName(ITEM_NAME_TYPE_LEVEL);
    }

    return nullptr;
}

int GetUserItemHaveNum(int item_no) {
    CUserDataManager *user_data = {};

    user_data = GetUserDataMan();

    if (user_data != nullptr) {
        return user_data->GetNumSameItem(item_no);
    }

    return 0;
}

int CheckItemOver() {
    CUserDataManager *user_data = GetUserDataMan();
    int               count = {};
    int               slot = {};
    int               end = {};

    if (user_data == nullptr) {
        return 0;
    }

    count = 0;
    slot = GetNowBagMax(ITEM_BOARD_MAIN);
    end = GetNowBagMax(ITEM_BOARD_ALL);

    for (; slot < end; slot++) {
        if (user_data->used_data[slot].item_no > 0) {
            count++;
        }
    }

    return count;
}

int CheckItemLimmitOver() {
    CUserDataManager *user_data = {};

    user_data = GetUserDataMan();

    if (user_data != nullptr) {
        return user_data->CheckItemLimmitOver();
    }

    return 0;
}

int CheckGetItemLimmitOver(int item_no, int count) {
    CUserDataManager *user_data = {};
    CDataCommon      *info = {};
    int               held = {};
    int               limit = {};
    int               take = {};
    int               bag_max = {};
    int               bag_room = {};
    int               i = {};
    CGameDataUsed    *entry = {};

    user_data = GetUserDataMan();

    if (user_data == nullptr) {
        return 0;
    }

    held = user_data->GetNumSameItem(item_no);
    info = GetCommonItemData(item_no);

    if (info == nullptr) {
        return 0;
    }

    limit = info->max_num - held;
    take = count;

    if (limit < count) {
        take = limit;
    }

    if (item_no == ITEM_ID_MAGIC_CRYSTAL || item_no == ITEM_ID_MAP) {
        return count;
    }

    int type = ConvertUsedItemType(info->type);

    if (type == USED_ITEM_TYPE_ITEM || (type == USED_ITEM_TYPE_ATTACH && item_no != ITEM_ID_SPECTOL && item_no != ITEM_ID_MONSTER_DROP)) {
        bag_max = GetNowBagMax(ITEM_BOARD_MAIN);
        bag_room = 0;
        i = 0;

        if (0 < bag_max) {
            do {
                entry = &user_data->used_data[i];

                if (entry->item_no <= 0) {
                    bag_room += info->stack_num;
                } else if (item_no == entry->item_no) {
                    bag_room += entry->CheckStackRemain();
                }

                i++;
            } while (i < bag_max);
        }

        if (info->max_num < bag_room) {
            bag_room = info->max_num;
        }

        if (bag_room < take) {
            take = bag_room;
        }

        held = user_data->GetNumSameItem(item_no);

        if (info->max_num < take + held) {
            take = 0;
        }
    } else if (user_data->SearchSpaceUsedData() < 0) {
        take = 0;
    }

    return take;
}

int CheckGetItemRemainNum(int item_no) {
    CUserDataManager *manager = GetUserDataMan();
    int               held = {};

    if (manager == nullptr) {
        return 0;
    }

    const CDataCommon *common = GetCommonItemData(item_no);

    if (common == nullptr) {
        return 0;
    }

    held = manager->GetNumSameItem(item_no);
    return common->max_num - held;
}

void CheckItemDngKey() {
    CUserDataManager *user_data = GetUserDataMan();
    CGameDataUsed    *item = {};
    int               bag_max = {};
    int               i = {};

    if (user_data != nullptr) {
        item = user_data->GetUsedDataPtr(0);
        bag_max = GetNowBagMax(ITEM_BOARD_ALL);

        for (i = 0; i < bag_max; i++, item++) {
            if (item->item_type == ITEM_DATA_DUNGEON_KEY) {
                item->Init();
            }
        }

        if (user_data->GetHp(USER_CHARA_MAX) < 1.0f) {
            user_data->chara_data[USER_CHARA_MAX].hp.now = 1.0f;
        }

        if (user_data->GetHp(USER_CHARA_MONICA) < 1.0f) {
            user_data->chara_data[USER_CHARA_MONICA].hp.now = 1.0f;
        }

        user_data->SetCharaStatusAttirbute(USER_CHARA_MAX, CHARA_STATUS_POISON, CHARA_STATUS_ATTR_MODE_CLEAR);
        user_data->SetCharaStatusAttirbute(USER_CHARA_MONICA, CHARA_STATUS_POISON, CHARA_STATUS_ATTR_MODE_CLEAR);
    }
}

void PlayerPartyCure() {
    CUserDataManager *user_data = GetUserDataMan();
    CMonsterBox      *monster_box = {};

    if (user_data != nullptr) {
        user_data->chara_data[USER_CHARA_MAX].hp.SetFillRate(1.0f);
        user_data->chara_data[USER_CHARA_MONICA].hp.SetFillRate(1.0f);
        user_data->SetCharaStatusAttirbute(USER_CHARA_MAX, CHARA_STATUS_ALL, CHARA_STATUS_ATTR_MODE_CLEAR);
        user_data->SetCharaStatusAttirbute(USER_CHARA_MONICA, CHARA_STATUS_ALL, CHARA_STATUS_ATTR_MODE_CLEAR);
        monster_box = &user_data->monster_box;

        if (monster_box != nullptr) {
            monster_box->AllCure();
        }
    }
}

void UserDataRefresh() {
    CUserDataManager *user_data = {};

    user_data = GetUserDataMan();

    if (user_data != nullptr) {
        user_data->RefreshParam();
    }
}

void DeleteErekiFish() {
    CFishAquarium *aquarium = {};
    CGameDataUsed *fish = {};
    int            i = {};

    aquarium = GetAquariumData();

    if (aquarium == nullptr) {
        return;
    }

    fish = aquarium->GetAquariumFishTop(AQUARIUM_TANK_FIRST);

    for (i = 0; i < 6; i++) {
        if (fish[i].item_no > 0 && (fish[i].data.fish.flags & BREEDFISH_FLAG_ELECTRIC)) {
            fish[i].Init();
            return;
        }
    }
}

int GetNowBagMax(int board) {
    return GetUserDataMan()->GetItemBoardMaxNum(board);
}

void LeaveMonicaItemCheck() {

    CUserDataManager *user_data = {};
    int               num = {};
    int               i = {};
    int               item_no = {};
    CGameDataUsed    *bag_item = {};
    CGameDataUsed    *free_slot = {};
    CHARA_DATA       *monica = {};

    user_data = GetUserDataMan();

    if (user_data != nullptr) {
        monica = user_data->GetCharaDataPtr(USER_CHARA_MONICA);

        if (monica != nullptr) {
            for (i = 0; i < 3; i++) {
                item_no = monica->active_item[i].item_no;
                num = monica->active_item[i].GetNum();

                if ((item_no > 0) && (num > 0)) {
                    bag_item = user_data->SearchItemOnItemBrd(item_no, ITEM_BOARD_MAIN);
                    free_slot = user_data->SearchSpaceUsedDataPtr();

                    if (bag_item != nullptr) {
                        if (bag_item->CheckTypeEnableStack() == 0) {
                            if (free_slot != nullptr) {
                                free_slot->CopyGameData(&monica->active_item[i]);
                                monica->active_item[i].Init();
                            }
                        } else {
                            bag_item->AddNum(num, 1);
                            monica->active_item[i].Init();
                        }
                    } else if (free_slot != nullptr) {
                        free_slot->CopyGameData(&monica->active_item[i]);
                        monica->active_item[i].Init();
                    }
                }
            }
        }
    }
}

void AquaFishFatigueClear() {
    CUserDataManager *user_data = {};
    CGameDataUsed    *fish = {};
    int               tank = {};
    int               i = {};
    CGameDataUsed    *tank_fish = {};
    int               slot = {};
    CFishAquarium    *aquarium = {};

    user_data = GetUserDataMan();

    if (user_data == nullptr) {
        return;
    }

    fish = user_data->GetUsedDataPtr(0);

    for (i = 0; i < 150; i++, fish++) {
        if (fish->item_no > 0 && fish->used_type == USED_ITEM_TYPE_FISH) {
            fish->data.fish.fatigue = 0;
            fish->data.fish.race_placement_flags = 0;
        }
    }

    aquarium = &user_data->aquarium;

    if (aquarium == nullptr) {
        return;
    }

    tank = 0;

    do {
        tank_fish = aquarium->GetAquariumFishTop(tank);

        if (tank_fish != nullptr) {
            for (slot = 0; slot < aquarium_fish_maxtbl[tank]; tank_fish++, slot++) {
                if (tank_fish->used_type == USED_ITEM_TYPE_FISH) {
                    tank_fish->data.fish.fatigue = 0;
                    tank_fish->data.fish.race_placement_flags = 0;
                }
            }
        }

        tank++;
    } while (tank < 3);
}

void DebugGetItem(CUserDataManager *user_data, int mode) {
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short cureItemtable[] = {
        0x10C,
        10,
        0x126,
        10,
        0x12A,
        10,
        0x160,
        10,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short itemtbl[] = {
        0x87,
        1,
        0x91,
        1,
        0x9B,
        1,
        0xA5,
        1,
        0xF6,
        1,
        0x88,
        1,
        0x9C,
        1,
        0xA6,
        1,
        0x89,
        1,
        0x98,
        1,
        0xA7,
        1,
        0xA,
        1,
        0x2,
        1,
        0x17,
        1,
        0x70,
        1,
        0x2A,
        1,
        0x5C,
        1,
        0x5D,
        1,
        0x62,
        1,
        0x6A,
        1,
        0x10C,
        5,
        0x126,
        3,
        0x12A,
        10,
        0x160,
        10,
        0x135,
        1,
        0x140,
        1,
        0x142,
        1,
        0x147,
        1,
        0x14C,
        1,
        0x14F,
        1,
        0x138,
        10,
        0x139,
        10,
        0x13A,
        10,
        0x134,
        1,
        0x72,
        1,
        0x103,
        1,
        0x104,
        1,
        0x16A,
        1,
        0x12E,
        1,
        0x167,
        1,
        0x165,
        1,
        0x171,
        1,
        0x137,
        1,
        0x182,
        1,
        0x82,
        1,
        0x83,
        1,
        0x7C,
        1,
        0x7D,
        1,
        0x105,
        1,
        0x78,
        1,
        0x73,
        1,
        0x108,
        1,
        0x10A,
        1,
        0xFC,
        1,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short start_tbl[] = {
        0x161,
        1,
        0x137,
        1,
        0x10C,
        5,
        0x126,
        3,
        0x12A,
        3,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short e3_town[] = {
        0x171,
        1,
        0x2,
        1,
        0xA,
        1,
        0x17,
        1,
        0x103,
        1,
        0x102,
        1,
        0x72,
        1,
        0x76,
        1,
        0x12E,
        1,
        0x139,
        3,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short e3_dng[] = {
        0x10C,
        12,
        0x126,
        7,
        0x12A,
        5,
        0x160,
        5,
        0x2,
        1,
        0xA,
        1,
        0x17,
        1,
        0x103,
        1,
        0x102,
        1,
        0x72,
        1,
        0x76,
        1,
        0x2A,
        1,
        0x5C,
        1,
        0x7C,
        1,
        0x118,
        8,
        0x87,
        1,
        0x91,
        1,
        0x9B,
        1,
        0xA5,
        1,
        0xF6,
        1,
        0x88,
        1,
        0xA6,
        1,
        0x134,
        1,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short e3_boss[] = {
        0x10C,
        12,
        0x126,
        8,
        0x12A,
        6,
        0x160,
        6,
        0x2,
        1,
        0xA,
        1,
        0x17,
        1,
        0x103,
        1,
        0x102,
        1,
        0x72,
        1,
        0x76,
        1,
        0x87,
        1,
        0x91,
        1,
        0x9B,
        1,
        0xA5,
        1,
        0xF6,
        1,
        0x88,
        1,
        0xA6,
        1,
        -1,
    };
    // Lists the townspeople enabled by the initial debug preset.
    static s8 init_partytbl[26] = {
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
        9,
        10,
        11,
        12,
        13,
        14,
        15,
        16,
        17,
        18,
        19,
        20,
        21,
        22,
        23,
        24,
        25,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short dbg_set1[] = {
        0x167,
        1,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short dbg_set2[] = {
        0x171,
        1,
        0x167,
        1,
        0x137,
        1,
        0x87,
        1,
        0x91,
        1,
        0x9B,
        1,
        0xA5,
        1,
        0xF6,
        1,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short dbg_set3[] = {
        0x171,
        1,
        0x167,
        1,
        0x137,
        1,
        0x87,
        1,
        0x91,
        1,
        0x9B,
        1,
        0xA5,
        1,
        0xF6,
        1,
        0x134,
        1,
        0x12E,
        1,
        -1,
    };
    // Stores item numbers and quantities for a debug preset, terminated by -1.
    static short subgame1[] = {
        0x9,
        1,
        0xB,
        1,
        0xC,
        1,
        0xD,
        1,
        0xE,
        1,
        -1,
    };

    CUserDataManager *manager = user_data;
    short            *items = {};
    short            *extra_items = {};
    CGameDataUsed    *attach = {};

    if (user_data == nullptr) {
        manager = GetUserDataMan();
    }

    if (manager == nullptr) {
        return;
    }

    manager->Initialize();
    manager->SetActiveChrNo(USER_CHARA_MAX);
    extra_items = nullptr;
    items = itemtbl;

    if (mode == 0) {
        manager->JoinPartyMember(USER_CHARA_MONICA);
        manager->EnableCharaChange(USER_CHARA_MONICA);
        int member = 0;

        do {
            s8 chara_no = init_partytbl[member];

            if (chara_no < 0) {
                break;
            }

            manager->SetPartyCharaStatus(chara_no, PARTY_CHARA_STATUS_JOIN);
            member++;
        } while (member < 32);

        manager->SetPartyCharaStatus(1, PARTY_CHARA_STATUS_IN_PARTY);
    }

    if (mode == 1 || mode == 2) {
        manager->LeavePartyMember(USER_CHARA_MONICA);
        CHARA_DATA *chara = manager->GetCharaDataPtr(USER_CHARA_MAX);

        if (mode == 1) {
            chara->equip[CHARA_EQUIP_MELEE].Init();
            chara->equip[CHARA_EQUIP_SUB].Init();
        }

        items = nullptr;
    }

    if (mode == 6) {
        manager->LeavePartyMember(USER_CHARA_MONICA);
        items = nullptr;
    }

    if (mode == 3) {
        items = e3_town;
    }

    if (mode == 4) {
        manager->JoinPartyMember(USER_CHARA_MONICA);
        manager->EnableCharaChange(USER_CHARA_MONICA);
        manager->EnableCharaChange(USER_CHARA_ROBO);
        manager->EnableCharaChange(USER_CHARA_MONSTER);
        items = e3_dng;
    }

    if (mode == 5) {
        manager->EnableCharaChange(USER_CHARA_ROBO);
        items = e3_boss;
    }

    short equip_no[4] = {0, 0, 0, 0};

    if (mode == 7) {
        items = dbg_set1;
        extra_items = &start_tbl[2];
    }

    if (mode == 8) {
        equip_no[0] = 2;
        items = dbg_set2;
        equip_no[1] = 0x17;
        extra_items = cureItemtable;
    }

    if (mode == 9) {
        equip_no[0] = 0x12;
        equip_no[1] = 0x19;
        items = dbg_set3;
        extra_items = cureItemtable;
        equip_no[2] = 0x30;
        equip_no[3] = 0x5C;
    }

    if (mode == 0x10 || mode == 0xF) {
        manager->chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_MELEE].Init();
        manager->chara_data[USER_CHARA_MAX].equip[CHARA_EQUIP_SUB].Init();

        if (mode == 0xF) {
            items = subgame1;
            manager->SetChrEquipDirect(USER_CHARA_MAX, 0xA);
        }

        if (mode == 0x10) {
            items = nullptr;
        }
    }

    if (items != nullptr) {
        for (int i = 0; items[i * 2] > 0; i++) {
            manager->GetItem(items[i * 2],
                             items[i * 2 + 1]);
        }

        if (mode == 0) {
            manager->monster_box.EnableChange(1);
            manager->monster_box.EnableChange(4);
            manager->DeleteItem(ITEM_ID_CORE, 1);
            MenuSeiton(manager->GetUsedDataPtr(0), 0x90);
        }

        if (mode == 4) {
            manager->SetChrEquip(USER_CHARA_MAX, 2);
            manager->SetChrEquip(USER_CHARA_MAX, 0x17);
            manager->DeleteItem(ITEM_ID_CORE, 1);
            manager->GetItem(ITEM_ID_IMPROVED_CORE, 1);
            manager->monster_box.EnableChange(1);
            manager->monster_box.EnableChange(4);
        }

        if (mode == 5) {
            attach = manager->SearchItemOnItemBrd(2, ITEM_BOARD_MAIN);

            if (attach != nullptr) {
                attach->data.weapon.status[WEAPON_STAT_ATTACK] = 0x13;
            }

            manager->SetChrEquip(USER_CHARA_MAX, attach);
            manager->DeleteItem(ITEM_ID_CORE, 1);
            manager->GetItem(ITEM_ID_IMPROVED_CORE, 1);
            manager->GetCharaDataPtr(USER_CHARA_MAX)->hp.now = 48.0f;
            manager->GetCharaDataPtr(USER_CHARA_MAX)->hp.max = 48.0f;
            manager->GetCharaDataPtr(USER_CHARA_MAX)->defence = 8;
        }

        int e0 = equip_no[0];

        if (e0 > 1) {
            manager->GetItem(e0, 1);
            manager->SetChrEquip(USER_CHARA_MAX, e0);
        }

        int e1 = equip_no[1];

        if (e1 > 1) {
            manager->GetItem(e1, 1);
            manager->SetChrEquip(USER_CHARA_MAX, e1);
        }

        int e2 = equip_no[2];

        if (e2 > 1) {
            manager->GetItem(e2, 1);
            manager->SetChrEquip(USER_CHARA_MONICA, e2);
        }

        int e3 = equip_no[3];

        if (e3 > 1) {
            manager->GetItem(e3, 1);
            manager->SetChrEquip(USER_CHARA_MONICA, e3);
        }

        if (extra_items != nullptr) {
            for (int i = 0; extra_items[i * 2] > 0; i++) {
                manager->GetItem(extra_items[i * 2],
                                 extra_items[i * 2 + 1]);
            }
        }
    }
}

CBattleCharaInfo BattleParamater;

#include "common.h"
#include "mw_runtime.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "gamedata.hpp"
#include "mainloop.hpp"
#include "menucls1.hpp"
#include "menucommon.hpp"
#include "platform/config.hpp"
#include "userdata.hpp"

namespace {

/**
 *
 * Lowest base attack of a rebalanced transformation: the Wind Gemron's, the lowest of the Gemrons'.
 *
 */
constexpr int kRebalancedMinimumAttack = 33;

/**
 *
 * Gives a table's entry for the current language, falling back to the first entry outside the table.
 *
 */
template <typename Entry, std::size_t Count>
const Entry &LanguageEntry(const std::array<Entry, Count> &table) {
    return LanguageCode >= 0 && static_cast<std::size_t>(LanguageCode) < Count ? table[LanguageCode] : table[0];
}

/**
 *
 * Gives the renameable name field of an owned item, or an empty span when its family has none.
 *
 */
std::span<char> RenameField(CGameDataUsed &item) {
    switch (item.used_type) {
        case USED_ITEM_TYPE_WEAPON:
            return item.data.weapon.name;
        case USED_ITEM_TYPE_ROBO_PART:
            return item.data.robopart.name;
        case USED_ITEM_TYPE_FISH:
            return item.data.fish.name;
        case USED_ITEM_TYPE_ATTACH:
            return item.data.attach.name;
        default:
            return {};
    }
}

/**
 *
 * Gives an item's message name, or nothing when the item has no message.
 *
 */
std::optional<std::string_view> MessageName(int item_no) {
    const char *message = GetItemMessage(item_no);
    if (message == nullptr) {
        return std::nullopt;
    }
    return std::string_view(message);
}

/**
 *
 * Gives the name an owned item is shown with, bounded by the field it is stored in.
 *
 */
std::optional<std::string_view> StoredName(CGameDataUsed &item) {
    switch (item.used_type) {
        case USED_ITEM_TYPE_WEAPON:
            return dc2::text::View(item.data.weapon.name, sizeof item.data.weapon.name);
        case USED_ITEM_TYPE_ROBO_PART:
            return dc2::text::View(item.data.robopart.name, sizeof item.data.robopart.name);
        case USED_ITEM_TYPE_FISH:
            return dc2::text::View(item.data.fish.name, sizeof item.data.fish.name);
        case USED_ITEM_TYPE_ATTACH:
            if (item.item_no == ITEM_ID_SPECTOL) {
                return dc2::text::View(item.data.attach.name, sizeof item.data.attach.name);
            }
            return MessageName(item.item_no);
        case USED_ITEM_TYPE_BOILED:
            return dc2::text::View(item.data.boiled.name, sizeof item.data.boiled.name);
        default:
            return MessageName(item.item_no);
    }
}

/**
 *
 * Words a cooked fish's name is written with in one language.
 *
 */
struct BoiledName {
    std::string_view prefix; /**< Text written before the fish's name. */
    bool             named;  /**< Whether the fish's name follows the prefix. */
};

/**
 * Shares Monica's absorption with her other unlocked transformation badges when enabled.
 */
void ShareTransformationAbs(CBattleCharaInfo &info, float amount) {
    if (!ConfigGet().shared_badge_exp || amount <= 0.0f) {
        return;
    }
    const bool transformed = info.chara_type == BATTLE_CHARA_MONSTER;
    if (info.chr_no != USER_CHARA_MONICA && !transformed) {
        return;
    }
    auto *user = GetUserDataMan();
    if (user == nullptr) {
        return;
    }
    const auto     *active = transformed ? info.chara_data.monster : nullptr;
    constexpr float shared_fraction = 0.25f;
    for (auto &badge : user->monster_box.monster) {
        if (badge.enable != 0 && &badge != active) {
            badge.abs.AddPoint(shared_fraction * amount);
            badge.LevelUp();
        }
    }
}

} // namespace

// Retail appends the level through sprintf with the item's name as the format, so a renamed weapon
// whose name holds '%' ran arbitrary conversions, and long names overran the static result.
char *CGameDataUsed::GetName(int name_type) {
    static char word[0x61];
    // Opening and closing quotation marks for each language, plain and renamed.
    static constexpr std::array<std::array<std::array<std::string_view, 2>, 2>, 8> symbol_tbl{
        {
         {{{"\x81w", "\x81x"}, {"\x81y", "\x81z"}}},
         {{{"\"", "\""}, {"\x81y", "\x81z"}}},
         {{{"\"", "\""}, {"'", "'"}}},
         {{{"\"", "\""}, {"'", "'"}}},
         {{{"\"", "\""}, {"'", "'"}}},
         {{{"\"", "\""}, {"'", "'"}}},
         {{{"\"", "\""}, {"'", "'"}}},
         {{{"\"", "\""}, {"\x81y", "\x81z"}}},
         }
    };

    const auto  name = StoredName(*this);
    const auto &quotes = LanguageEntry(symbol_tbl)[rename_flag != 0 ? 1 : 0];
    std::string text;

    if (name) {
        if (name_type == ITEM_NAME_TYPE_QUOTED) {
            text = quotes[0];
            text += *name;
        }
        if (name_type == ITEM_NAME_TYPE_PLAIN || name_type == ITEM_NAME_TYPE_LEVEL) {
            text = *name;
        }
    }

    if (name_type > ITEM_NAME_TYPE_PLAIN && (used_type == USED_ITEM_TYPE_WEAPON || used_type == USED_ITEM_TYPE_ATTACH)) {
        const int level = GetLevel();
        if (level > 0) {
            if (LanguageCode > 0) {
                text += std::format(" + {}", level);
            } else {
                // Japanese writes the level with full-width digits after a full-width plus.
                text += "\x81{";
                for (const char digit : std::to_string(level)) {
                    text += dc2::text::View(MenuBigNum[digit - '0']);
                }
            }
        }
    }

    if (name && name_type == ITEM_NAME_TYPE_QUOTED) {
        text += quotes[1];
    }

    std::memset(word, 0, sizeof word);
    dc2::text::Copy(word, text);
    return word;
}

// Retail formats the cooked name into 64 bytes and copies it into the 22-byte boiled name, which
// ordinary localised fish names overran into the item's other fields.
int CGameDataUsed::Boiled() {
    static constexpr std::array<BoiledName, 7> basefish{
        {
         {.prefix = " ", .named = false},
         {.prefix = "Grilled ", .named = true},
         {.prefix = "R[UNI00f4]tir ", .named = true},
         {.prefix = "Ger[UNI00f6]steter ", .named = true},
         {.prefix = "Cuoci ", .named = true},
         {.prefix = "Asar ", .named = true},
         {.prefix = "Roast ", .named = true},
         }
    };

    const auto &words = LanguageEntry(basefish);
    std::string text{words.prefix};
    if (words.named) {
        text += dc2::text::View(GetName(ITEM_NAME_TYPE_PLAIN));
    }

    // ConvertFontCode only shortens text, so the source and its result share one bound.
    std::array<char, 0x40> source{};
    std::array<char, 0x40> converted{};
    dc2::text::Copy(source, text);
    ConvertFontCode(source.data(), converted.data());
    converted.back() = '\0';

    const int value = data.fish.size / 100 + (data.fish.param[BREEDFISH_STAT_BOOST] + data.fish.param[BREEDFISH_STAT_ENDURANCE] + data.fish.param[BREEDFISH_STAT_TENACITY]) / 3;
    const int base_item_no = item_no;
    dc2::text::Copy(data.boiled.name, dc2::text::View(converted.data(), converted.size()));
    data.boiled.base_item_no = base_item_no;
    data.boiled.value = value + 0x14;
    item_type = ITEM_DATA_BOILED;
    used_type = USED_ITEM_TYPE_BOILED;
    item_no = ITEM_ID_BOILED_FISH;
    return true;
}

// Retail accepts any name under 32 bytes for every family, overrunning the 21-byte fish name and the
// 26-byte attachment name. Names are cut to the family's field instead, never inside a bracketed tag
// such as a PAL accent ([UNI00e9]), which the font would print as text.
void CGameDataUsed::SetName(char *name) {
    const auto field = RenameField(*this);
    const auto text = dc2::text::View(name);
    if (field.empty() || name == nullptr || !dc2::text::Fits(text, 0x20)) {
        return;
    }

    auto kept = dc2::text::Fit(text, field.size() - 1);
    if (kept.size() < text.size()) {
        // Brackets count only at character starts: a Shift-JIS trail byte can be 0x5B or 0x5D.
        std::size_t open = std::string_view::npos;
        for (std::size_t at = 0; at < kept.size(); at += dc2::text::IsShiftJisLead(static_cast<unsigned char>(kept[at])) ? 2 : 1) {
            if (kept[at] == '[') {
                open = at;
            } else if (kept[at] == ']') {
                open = std::string_view::npos;
            }
        }
        kept = kept.substr(0, open);
    }
    dc2::text::Copy(field, kept);
    const char *default_name = GetItemMessage(item_no);
    rename_flag = default_name != nullptr && std::strcmp(default_name, field.data()) != 0 ? 1 : 0;
}

// Retail quotes an attachment's 26-byte name, which a save can leave unterminated, through sprintf
// into 64 bytes; the native copy reads the name only within its field.
void CGameDataUsed::GetMsgAddInfo(char **message, char **extra_message, int *values) {
    static char temp[0x40];

    if (values != nullptr) {
        values[0] = 0;
    }
    if (extra_message != nullptr) {
        *extra_message = nullptr;
    }
    *message = GetName(ITEM_NAME_TYPE_QUOTED);

    switch (used_type) {
        case USED_ITEM_TYPE_ITEM:
            if (item_no == ITEM_ID_MEDAL_HOLDER) {
                values[0] = GetUserDataMan()->GetYarikomiMedal();
            }
            break;
        case USED_ITEM_TYPE_WEAPON:
            if (values != nullptr) {
                values[0] = GetLevel();
            }
            break;
        case USED_ITEM_TYPE_ATTACH: {
            const ATTACH_USED &body = data.attach;
            if (values != nullptr) {
                values[0] = static_cast<s8>(body.spectol_type) == SPECTOL_TYPE_WEAPON ? body.level : 0;
                values[1] = body.spectol_value;
            }

            const bool                      spectrumised = static_cast<s8>(body.spectol_type) != SPECTOL_TYPE_NONE;
            std::optional<std::string_view> source;
            if (spectrumised) {
                source = dc2::text::View(body.name, sizeof body.name);
            } else {
                source = MessageName(item_no);
            }
            *message = spectrumised ? data.attach.name : GetItemMessage(item_no);
            if (source) {
                // Japanese quotes with corner brackets, other languages with double quotes.
                const auto quoted = LanguageCode == 0 ? std::format("\x81w{}\x81x", *source) : std::format("\"{}\"", *source);
                dc2::text::Copy(temp, quoted);
                *message = temp;
            }

            *extra_message = GetName(ITEM_NAME_TYPE_LEVEL);
            break;
        }
        default:
            break;
    }
}

/**
 * Returns the transformation's attack with the optional base floor and faster level growth, and the retail cap.
 */
int MOS_CHANGE_PARAM::GetAttackVol(int monster_no) {
    if (monster_no < 0) {
        monster_no = monster_id;
    }
    const auto *param = GetMonsterHengeParam(monster_no);
    if (param == nullptr) {
        return 0;
    }
    const bool  rebalanced = ConfigGet().transformation_stats;
    const int   base = rebalanced ? std::max<int>(param->attack, kRebalancedMinimumAttack) : param->attack;
    const float growth = rebalanced ? 4.0f : 2.0f;
    const float scale = 1.0f + growth * (static_cast<float>(level) / 98.0f);
    return std::min(fptosi(static_cast<float>(base) * scale), 999);
}

/**
 * Returns the transformation's defence, optionally raised to Monica's defence, with the retail cap.
 */
int MOS_CHANGE_PARAM::GetDefenceVol(int monster_no) {
    if (monster_no < 0) {
        monster_no = monster_id;
    }
    const auto *param = GetMonsterHengeParam(monster_no);
    if (param == nullptr) {
        return 0;
    }
    int value = fptosi(static_cast<float>(param->defence) + static_cast<float>(GetDegreeLevel() * 2));
    if (ConfigGet().transformation_stats) {
        auto *user = GetUserDataMan();
        auto *monica = user != nullptr ? user->GetCharaDataPtr(USER_CHARA_MONICA) : nullptr;
        if (monica != nullptr) {
            value = std::max(value, static_cast<int>(monica->defence));
        }
    }
    return std::min(value, 999);
}

/**
 * Adds absorption to the active equipment or badge and applies the optional transformation rewards.
 */
float CBattleCharaInfo::AddAbs(int slot, float amount, int *leveled_up) {
    ShareTransformationAbs(*this, amount);
    auto *gage = GetNowAccessAbs(slot);
    if (gage == nullptr) {
        return 0.0f;
    }
    if (chara_type == BATTLE_CHARA_ROBO) {
        gage->now += amount;
        GetUserDataMan()->AddRoboAbs(amount);
        return 0.0f;
    }
    if (chara_type == BATTLE_CHARA_MONSTER) {
        auto *badge = chara_data.monster;
        if (badge != nullptr) {
            badge->abs.AddPoint(ConfigGet().transformation_exp ? 2.0f * amount : amount);
            if (badge->LevelUp() != 0 && leveled_up != nullptr) {
                *leveled_up = true;
            }
        }
        return 0.0f;
    }
    if (equip == nullptr || (chr_no == USER_CHARA_MAX && slot == 0 && equip->IsFishingRod() != 0)) {
        return 0.0f;
    }
    gage->AddPoint(amount);
    if (gage->max == 0.0f) {
        return 0.0f;
    }
    const float rate = gage->GetRate();
    if (LevelUpWeapon(&equip[slot]) != 0 && leveled_up != nullptr) {
        *leveled_up = true;
    }
    return rate;
}
