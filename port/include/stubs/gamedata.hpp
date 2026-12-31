#pragma once
#include <gamedata.hpp>

class mgCMemory;

// The native item-table tags keep their cursors inside the retail tables through these.
extern CDataCommon   *comdatapt asm("GameData_CommonCursor");
extern int            comdatapt_num asm("GameData_CommonCount");
extern CDataCommon    local_com_itemdata[ITEM_COMMON_DATA_MAX] asm("GameData_CommonItems");
extern CDataWeapon    local_weapondata[ITEM_WEAPON_DATA_MAX] asm("GameData_Weapons");
extern short          local_itemdatano_converttable[ITEM_NO_MAX] asm("GameData_ItemIndex");
extern CDataItem      local_itemdata[ITEM_USABLE_DATA_MAX] asm("GameData_Items");
extern CDataAttach    local_attachdata[ITEM_ATTACH_DATA_MAX] asm("GameData_Attachments");
extern CDataRoboPart  local_robodata[ITEM_ROBO_DATA_MAX] asm("GameData_RoboParts");
extern CDataBreedFish local_fishdata[ITEM_FISH_DATA_MAX] asm("GameData_Fish");
extern short          local_guarddata[ITEM_GUARD_DATA_MAX] asm("GameData_Guards");
