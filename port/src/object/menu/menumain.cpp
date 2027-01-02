#include "common.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "asset_directory.hpp"
#include "assets/data_registry.hpp"
#include "charasetup.hpp"
#include "dataread.hpp"
#include "dngfloor.hpp"
#include "dngmenu.hpp"
#include "dynamicanime.hpp"
#include "editmenu.hpp"
#include "event_func.hpp"
#include "font.hpp"
#include "gamedata.hpp"
#include "gamepad.hpp"
#include "inventmn.hpp"
#include "log/game_output.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "map.hpp"
#include "mapselect.hpp"
#include "memcard.hpp"
#include "memory/tracked_copy.hpp"
#include "menu_world.hpp"
#include "menuaqua.hpp"
#include "menucapt.hpp"
#include "menuchr.hpp"
#include "menucls1.hpp"
#include "menucommon.hpp"
#include "menudraw.hpp"
#include "menumain.hpp"
#include "menumap.hpp"
#include "menuop.hpp"
#include "menushop.hpp"
#include "menusys.hpp"
#include "menusystemdata.hpp"
#include "mg_drawprim.hpp"
#include "mg_math.hpp"
#include "mg_texture.hpp"
#include "mglib.hpp"
#include "nameregi.hpp"
#include "nowload.hpp"
#include "pal_timing.hpp"
#include "prespr.hpp"
#include "render/renderer.hpp"
#include "render/texture_runtime.hpp"
#include "savedata.hpp"
#include "scenesnd.hpp"
#include "scriptinterpreter.hpp"
#include "sound.hpp"
#include "stubs/menumain.hpp"
#include "sysmes.hpp"
#include "text/bounded.hpp"
#include "texture_source.hpp"
#include "userdata.hpp"

/**
 *
 * Storage for the current menu forms and resources.
 *
 */
static mgCMemory MenuMainStack;

/**
 *
 * Storage prepared for the next sub-menu.
 *
 */
static mgCMemory MenuMainStack_Next;

/**
 *
 * Primitive builder used by menu drawing.
 *
 */
static mgCDrawPrim MenuPrimFix;

/**
 *
 * Memory over the shared menu texture pack.
 *
 */
mgCMemory MenuMainTextureReadBuf;

/**
 *
 * Memory used to read menu sounds.
 *
 */
mgCMemory MenuSoundBuffer;

/**
 *
 * Font used to draw the scrolling topic message.
 *
 */
static CMenuFont TopicFont;

/**
 *
 * Primitive builder currently used by the menu.
 *
 */
static mgCDrawPrim *MenuPrim = &MenuPrimFix;

/**
 *
 * Processes selection and closing of the top menu.
 *
 */
int MenuInternSelectKey();

/**
 *
 * Draws the top menu and its messages.
 *
 */
void MenuInternSelectDraw();

/**
 *
 * Key handler for each menu mode.
 *
 */
static int (*menu_keyfunctbl[MENU_MODE_NUM])() = {
    MenuInternSelectKey,
    MenuInternSelectKey,
    MenuItemKey,
    MenuGeoramaKey,
    MenuCharaChangeKey,
    MenuInventKey,
    WorldMoveKey,
    MenuOptionKey,
    MenuManualKey,
    nullptr,
    MenuMonsterBoxKey,
    DngTreeMapKey,
    MenuShopKey,
    MenuSaveKey,
    MenuSaveKey,
    MenuItemSelectKey,
    MenuInventKey,
    MenuChapterKey,
    MenuAquaKey,
    MenuRemovalKey,
    NameRegistKey,
    MenuGyoraceFishSelKey,
    MenuNPCQuestViewKey,
    MenuCostumeKey,
    KeyMainCharaBG,
    GyoraceMenuKey,
    SphidaMenuKey,
    MonsterBookKey,
    SubGameSaveKey,
    SphidaScoreViewKey};

/**
 *
 * Draw handler for each menu mode.
 *
 */
static void (*menu_drawfunctbl[MENU_MODE_NUM])() = {
    MenuInternSelectDraw,
    MenuInternSelectDraw,
    MenuItemDraw,
    MenuGeoramaDraw,
    MenuCharaChangeDraw,
    MenuInventDraw,
    WorldMoveDraw,
    MenuOptionDraw,
    MenuManualDraw,
    nullptr,
    MenuMonsterBoxDraw,
    DngTreeMapDraw,
    MenuShopDraw,
    MenuSaveDraw,
    MenuSaveDraw,
    MenuItemSelectDraw,
    MenuInventDraw,
    MenuChapterDraw,
    MenuAquaDraw,
    MenuRemovalDraw,
    NameRegistDraw,
    MenuGyoraceFishSelDraw,
    MenuNPCQuestViewDraw,
    MenuCostumeDraw,
    DrawMainCharaBG,
    GyoraceMenuDraw,
    SphidaMenuDraw,
    MonsterBookDraw,
    SubGameSaveDraw,
    SphidaScoreViewDraw};

int   CheckItemTable(int item_no, int *photos);
void  MenuPolygonSetEnv();
void  MenuPolygonEnvReset();
int   PauseEnable(int enable);
void  EdEventMenuExit();
short CheckEventDay(int *remaining_hours);
void  MenuWorldTrans();
void  MenuDebugModeDraw();
void  DrawMenuTopic();

static inline void SetCursorPos(CMenuKeyFunc *keys, int *pos) {
    keys->MenuSetPos(pos[0], pos[1]);
}

/**
 *
 * Sets a menu form's position from integer screen coordinates.
 *
 */
static inline void SetFormPoint(CMenuPosDataForm *form, int x, int y) {
    form->x = static_cast<float>(x);
    form->y = static_cast<float>(y);
}

/**
 *
 * Stores a destination point for menu movement.
 *
 */
struct MovePoint {
    int x; /**< Horizontal coordinate of the destination. */
    int y; /**< Vertical coordinate of the destination. */
};

/**
 *
 * Top menu mode to go back to for each top-menu open type.
 *
 */
struct MenuKeyPageTable {
    int mode[2]; /**< Top menu mode for a town and for a dungeon. */
};

/**
 *
 * Pairs names used for a menu area.
 *
 */
struct AreaNameItems {
    char *name[2]; /**< Names for the two area entries. */
};

/**
 *
 * Stores the two coordinates of a menu board.
 *
 */
struct BoardPosition {
    int value[2]; /**< Horizontal and vertical board coordinates. */
};

/**
 *
 * Stores menu widths for supported languages.
 *
 */
struct LanguageWidths {
    int value[9]; /**< Width values indexed by language. */
};

/**
 *
 * Pairs a monster name with its message.
 *
 */
struct MonsterTableEntry {
    short name_no;    /**< Message number for the monster name. */
    short message_no; /**< Message number for the monster description. */
};

/**
 *
 * Images entered for the top-menu icon sheet.
 *
 */
static char *fname_1858[2] = {
    "mb2.pac",
    nullptr};

/**
 *
 * Point that the menu camera looks at by default.
 *
 */
static float menu_basedgRef[4] = {0.0f, 0.0f, -100.0f, 1.0f};
/**
 *
 * Default position of the menu camera.
 *
 */
static float menu_basedgCamPos[4] = {0.0f, 0.0f, 100.0f, 1.0f};

/**
 *
 * Main menu resource packs selected by layout mode.
 *
 */
static char *menu_main_cfgname_1620[2] = {
    "men0.pac",
    "men0.pac"};

namespace {
/**
 *
 * Messages of the Quit Game row.
 *
 */
enum class QuitMessage {
    Question = 0xC46, /**< "Are you sure you want to quit without saving?" */
    Help = 0xC58,     /**< "Return to title screen?" */
};

/**
 *
 * Layout of the Quit Game row, whose cell DrawMenuLabel letters.
 *
 */
char quit_row_layout[] = R"({"schema_version": 2, "kind": "menu_layout", "operations": [
    {"op": "texture_offset", "index": 99},
    {"op": "texture_sheet", "block_slot": 1, "sheet": "mnmain", "textures": [{"name": "mi_quit_ic", "rect": [0, 0, 112, 24]}]},
    {"op": "form_offset", "index": 95},
    {"op": "form", "name": "mi7", "parts": [{"part": "normal", "name": "mi0", "texture": "mi_quit_ic", "xy": [0, 0]}],
     "settings": [{"set": "parts_capacity", "count": 1}, {"set": "draw_flag", "draw": 0}, {"set": "move_rate", "rate": [4.0, 4.0]}]},
    {"op": "init_drawlist"}, {"op": "reset_texinfo"}]})";
} // namespace

/**
 *
 * Sub-menu destinations for town and dungeon top menus.
 *
 */
static int CommonMenuModeID[2][8] = {
    {MENU_MODE_ITEM, MENU_MODE_CHARA_CHANGE, MENU_MODE_INVENT, MENU_MODE_WORLD_MOVE,
     MENU_MODE_OPTION, MENU_MODE_MANUAL, MENU_MODE_QUIT, -1},
    {MENU_MODE_ITEM, MENU_MODE_CHARA_CHANGE, MENU_MODE_INVENT, MENU_MODE_DNG_TREE_MAP,
     MENU_MODE_OPTION, MENU_MODE_MANUAL, MENU_MODE_QUIT, -1}
};

/**
 *
 * Actions that move the area and time boards into or out of the menu.
 *
 */
static char *acttbl_1682[2] = {
    "\x92\x86\x82\xD6",
    "\x8A\x4F\x82\xD6"};

/**
 *
 * Foreground colors of the topic ticker's edge gradient.
 *
 */
static float menu_maintopic_colortbl[4][4] = {
    {86.0f, 169.0f, 104.0f, 64.0f},
    {86.0f, 169.0f, 104.0f, 0.0f },
    {86.0f, 169.0f, 104.0f, 64.0f},
    {86.0f, 169.0f, 104.0f, 0.0f }
};

/**
 *
 * Shadow colors of the topic ticker's edge gradient.
 *
 */
static float menu_maintopic_colortbl_shadow[4][4] = {
    {42.0f, 34.0f, 20.0f, 110.0f},
    {42.0f, 34.0f, 20.0f, 0.0f  },
    {42.0f, 34.0f, 20.0f, 110.0f},
    {42.0f, 34.0f, 20.0f, 0.0f  }
};

/**
 *
 * Current opacity of the scrolling topic ticker.
 *
 */
static int MenuTopicAlpha = 128;

/**
 *
 * Topic messages selected by language and category.
 *
 */
static char *topic_tbl_1777[7][3] = {
    {"", " ",                                         " "                                },
    {"", "Fishing Contest: %d hr(s). to go",          "Finny Frenzy: %d hr(s). to go"    },
    {"", "Tournoi de p[UNI00ea]che : encore %d h(s)", "Meill. nageoires : encore %d h(s)"},
    {"", "Angelturnier: Noch %d Std.",                "Fl.-Fieber: Noch %d Std."         },
    {"", "Torneo di Pesca: ancora %d ora/e",          "Pinna Sprint: ancora %d ora/e"    },
    {"", "Concurso Pesca: %d h. para salir",          "Finny Frenzy: %d h. para salir"   },
    {"", "Concurso Pesca: %d h. para salir",          "Finny Frenzy: %d h. para salir"   }
};

/**
 *
 * Monster names and descriptions displayed by bookshelves.
 *
 */
static MonsterTableEntry monster_table[11] = {
    {0,   269},
    {220, 280},
    {8,   318},
    {0,   0  },
    {164, 211},
    {72,  225},
    {124, 234},
    {44,  289},
    {176, 276},
    {236, 189},
    {0,   0  }
};

/**
 *
 * Message resources selected by sub-menu mode.
 *
 */
static char *filetbl_2141[17] = {
    "itemmn0.pac",
    "",
    "chrchg0.pac",
    "inv2_bg.pac",
    "",
    "op1.pac",
    "manual1.pac",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    ""};

/**
 *
 * Scene that the menu opens over.
 *
 */
CScene *MenuMainScene;

/**
 *
 * Save data that the menu shows and changes.
 *
 */
CSaveData *MenuActiveSaveData;

/**
 *
 * Player data within the active save data.
 *
 */
CUserDataManager *MenuUserDataManPtr;

/**
 *
 * Menu system record within the active save data.
 *
 */
CMenuSystemData *MenuSystemDataPtr;

/**
 *
 * Option settings within the active save data.
 *
 */
SV_CONFIG_OPTION *MenuConfigPtr;

/**
 *
 * Dungeon progress record within the active save data.
 *
 */
CSaveDataDungeon *MenuSaveDataDungeonPtr;

/**
 *
 * Aquarium within the active save data.
 *
 */
CFishAquarium *MenuFishAquarium;

/**
 *
 * Map that the menu was opened on.
 *
 */
s16 MenuNowMapNo;

/**
 *
 * Type of the map that the menu was opened on.
 *
 */
s16 MenuNowMapType;

/**
 *
 * Time of day, in hours, shown on the time board.
 *
 */
float MenuNowTime;

/**
 *
 * Non-zero when the menu opened because items overflow.
 *
 */
s8 ItemOverFlowCheckFlag;

/**
 *
 * Camera and lighting that the menu draws its models with.
 *
 */
MENU_DRAW_ENV *MenuDrawEnv;

/**
 *
 * Key handling and state shared by every menu mode.
 *
 */
CMenuKeyFunc *MenuCommonInfo;

/**
 *
 * Texture block and texture that the top menu shares with the menu modes.
 *
 */
MENU_ETC_INFO MenuEtcInfo;

/**
 *
 * Item being moved between lists.
 *
 */
CMenuMoveItem *MenuMoveItemPtr;

/**
 *
 * Form named mi2 in the main menu layout, whose move speed the top menu sets.
 *
 */
CMenuPosDataForm *MenuFormMI2;

/**
 *
 * Frames the menu has run, wrapping after ten million.
 *
 */
int MenuItemCommandCounter;

/**
 *
 * Non-zero while the menu debug display is on.
 *
 */
int menu_debug_flag;

/**
 *
 * Item use state shared by the item menus.
 *
 */
CMenuItemUse MenuItemUse;

/**
 *
 * Arguments the main menu uses when a game loop passes none.
 *
 */
MENU_INIT_ARG MenuArg;

/**
 *
 * Active top-menu state.
 *
 */
CMenuInter *CMenuInterPt;

/**
 *
 * Help and restriction messages for the selected sub-menu.
 *
 */
static CDC2Mes *MenuInterMes;

/**
 *
 * Whether the top-menu message window is visible.
 *
 */
static signed char MenuInterMesDrawFlag;

/**
 *
 * Board showing the current area name.
 *
 */
static CMenuPosDataForm *MenuAreaBrdForm;

/**
 *
 * Board showing the current day and time.
 *
 */
static CMenuPosDataForm *MenuTimeBrdForm;

/**
 *
 * Name displayed on the menu area board.
 *
 */
static char *MenuAreaName;

/**
 *
 * Enemy sound volume restored when the menu closes.
 *
 */
static float SndPortVol_Enemy;

/**
 *
 * Where the main menu was opened. @see MenuLoopType
 *
 */
static signed char MenuLoopType;

/**
 *
 * Flags that tell the game loop what else the menu did. @see MenuEtcFlag
 *
 */
static int MenuEtcSpecialCode;

/**
 *
 * Background-music volume restored when the menu closes.
 *
 */
static int MenuBGMVolume_Save;

/**
 *
 * Fade direction of the topic ticker.
 *
 */
static short MenuTopicAlphaCalc;

/**
 *
 * Texture atlas containing the topic ticker backing.
 *
 */
static mgCTexture *TopicTex;

/**
 *
 * Lighting state restored when the menu closes.
 *
 */
static int old_light_menu;

/**
 *
 * Whether invention is available in the top menu.
 *
 */
static u8 HatumeiMenuOkFlag;

/**
 *
 * Whether the world map is available in the top menu.
 *
 */
static u8 WorldMapOkFlag;

/**
 *
 * Whether the help menu is available in the top menu.
 *
 */
static u8 ManualMenuOkFlag;

/**
 *
 * Whether the dungeon map is available in the top menu.
 *
 */
static u8 DngMoveMenuOkFlag;

/**
 *
 * Whether this frame has already drawn the menu.
 *
 */
static u8 MenuDoubleDrawCheck;

/**
 *
 * Topic message category selected for the ticker.
 *
 */
static short MenuTopicType;

/**
 *
 * Width of the scrolling topic message.
 *
 */
static short MenuTopicLength;

/**
 *
 * Horizontal position of the scrolling topic message.
 *
 */
static int TopicFontX;

/**
 *
 * Storage for the top-menu state.
 *
 */
static CMenuInter CMenuInterStatic;

/**
 *
 * Player position restored when the menu closes.
 *
 */
float menu_old_chara_position[4];

/**
 *
 * Player rotation restored when the menu closes.
 *
 */
float menu_old_chara_rotation[4];

/**
 *
 * Path buffer used to locate the menu configuration.
 *
 */
static char workchr_1622[0x60];

/**
 *
 * Sub-menu destinations after availability filtering.
 *
 */
static int CommonMenuModeID2[8];

/**
 *
 * End code of the previously closed menu.
 *
 */
int MenuPrevEndCode = -1;

/**
 *
 * Texture block of the active sub-menu background.
 *
 */
int MenuBGTextureBlock = -1;

/**
 *
 * Texture block containing menu item icons.
 *
 */
int MenuItemIconTextureBlock = -1;

void MenuScreenBlackBeltSet(int show) {
}

int GetMenuLoopType() {
    return MenuLoopType;
}

int CheckTrushMenu() {
    short open_type = MenuCommonInfo->open_type;

    if (open_type == MENU_OPEN_MAIN_TOWN_ITEM_OVER || open_type == MENU_OPEN_MAIN_DUNGEON_ITEM_OVER) {
        return true;
    }

    return false;
}

CSaveDataDungeon *menu_GetSaveDataDungeon() {
    CSaveData *save_data = {};

    save_data = GetSaveData();

    if (save_data != nullptr) {
        return &save_data->save_dungeon;
    }

    return nullptr;
}

DNG_BATTLE_AREA *menu_GetBattleAreaScene() {
    CScene *scene = {};

    scene = GetMainScene();

    if (scene != nullptr) {
        return &scene->battle_area;
    }

    return nullptr;
}

CMenuSystemData *GetMenuSysData() {
    CSaveData *save_data = {};

    save_data = GetSaveData();

    if (save_data != nullptr) {
        return &save_data->menu_system_data;
    }

    return nullptr;
}

int CheckBitFlagMenu(int flag_no) {
    CSaveData *save_data = {};

    save_data = GetSaveData();

    if (save_data != nullptr) {
        return save_data->GetBitFlag(flag_no);
    }

    return 0;
}

int CheckShortFlagMenu(int flag_no) {
    CSaveData *save_data = {};

    save_data = GetSaveData();

    if (save_data != nullptr) {
        return save_data->GetShortFlag(flag_no);
    }

    return 0;
}

int CheckStartChapter8(CSaveData *save_data) {
    if (save_data == nullptr) {
        return false;
    }

    if (save_data->GetBitFlag(SAVE_FLAG_CHAPTER_8) == 1) {
        if (!save_data->GetBitFlag(SAVE_FLAG_CHAPTER_8_STARTED)) {
            return true;
        }
    }

    return false;
}

void InitMenuEtcSpecialFlag() {
    MenuEtcSpecialCode = 0;
}

int SetMenuEtcFlag(int flags) {
    MenuEtcSpecialCode |= flags;
    return MenuEtcSpecialCode;
}

int GetMenuEtcFlag() {
    return MenuEtcSpecialCode;
}

mgCDrawPrim *GetMenuPrim() {
    return MenuPrim;
}

void MenuMainImageDataEnter(int block) {
    u8 *image = {};

    image = GetMenuMainIMGPtr();

    if (image != nullptr) {
        mgTexManager.EnterIMGFile(image,
                                  block, nullptr, nullptr);
        MenuPosData->ResetTextureBlockNo("mnmain", block);
    }
}

void SetMenuFrameRate(int value) {
    mgFrameRate = value;
}

void SetMenuKeyCtrlEnv(int layout) {
    GamePad__2.AutoRepeatOff();
    GamePad__2.MenuModeOff();

    if (layout == 0) {
        GamePad__2.SetAutoRepeat(PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT, 15, 4);
        GamePad__2.MenuModeOn(120);
    } else if (layout != 1 && layout == 2) {
        GamePad__2.SetAutoRepeat(PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_L1 | PAD_R1, 15, 4);
        GamePad__2.MenuModeOn(120);
    }
}

void DisablePadReset(int disable) {
    DNG_BATTLE_AREA *area = {};

    if (GetNowLoopNo() == LOOP_DUNGEON) {
        area = menu_GetBattleAreaScene();

        if (area != nullptr) {
            if (disable != 0) {
                area->pause_flag |= DNG_PAUSE_PAD_RESET;
            } else {
                area->pause_flag &= ~DNG_PAUSE_PAD_RESET;
            }
        }
    }
}

void MakeMenuTopic();
int  MenuInternInit(mgCMemory *stack, int open_type, int capture);

/**
 *
 * Rounds a byte count up to a number of 16-byte allocation blocks.
 *
 */
static inline u_int align16_blocks(u_int size) {
    if (size & 0xF) {
        return (size >> 4) + 1;
    }

    return size >> 4;
}

int MenuMainInit(MENU_INIT_ARG *arg);

int MenuMainExit();

int MenuMainLoop() {
    int next_mode = MenuMainKey();
    MenuMainDraw();
    return next_mode;
}

int MenuMainKey() {
    int   result = {};
    short open_type = {};
    int   menu = {};

    MenuWorldTrans();
    MenuPolygonSetEnv();
    ReadBG();
    MenuCommonInfo->SelDataInit();
    MenuMainFrameStep();
    MenuAreaBoardNameStep();

    if (DebugFlag != 0 && GamePad__2.Down(PAD_R3) != 0) {
        menu_debug_flag ^= 1;
    }

    result = menu_keyfunctbl[MenuCommonInfo->now_mode]();

    switch (result) {
        case 1:
            open_type = MenuCommonInfo->open_type;

            switch (open_type) {
                case MENU_OPEN_MAIN_TOWN:
                case MENU_OPEN_MAIN_DUNGEON: {
                    menu = MenuCommonInfo->now_mode;

                    if (menu >= MENU_MODE_ITEM && menu < MENU_MODE_SHOP) {
                        MenuKeyPageTable page_table = {
                            {MENU_MODE_MAIN_TOWN, MENU_MODE_MAIN_DUNGEON}
                        };
                        MenuCommonInfo->now_mode = page_table.mode[open_type];
                        MenuCommonInfo->key_enable = true;

                        if (MenuCommonInfo->cursor_form != nullptr) {
                            MenuCommonInfo->cursor_form->draw_flag = true;
                        }

                        MenuCommonInfo->CursorFadeIn(10.0f, 1);
                        MenuCommonInfo->SetVibeCnt(60, 30);
                        CMenuInterPt->cursor_jump = true;
                        MenuPosData->FormInfoClear(10, 80);
                        MenuPosData->InitDrawList();
                        result = 0;
                        CMenuInterPt->step = MENU_INTER_STEP_SELECT;
                        CMenuInterPt->help_update = true;
                        MenuCommonInfo->cursor = CMenuInterPt->select_no;

                        if (menu == MENU_MODE_DNG_TREE_MAP || menu == MENU_MODE_WORLD_MOVE) {
                            MenuMainScene->fade.FadeIn(40);
                            ReturnMenuIntern(0);
                        }

                        MenuTopicAlphaCalc = 0;
                    }
                } break;
            }

            break;
        case 2:
            if (MenuCommonInfo->now_mode == MENU_MODE_CHARA_CHANGE) {
                MenuMainScene->fade.FadeIn(40);
            }

            break;
    }

    MenuItemCommandCounter++;

    if (MenuItemCommandCounter > 10000000) {
        MenuItemCommandCounter = 0;
    }

    MenuCommonInfo->frame_parity ^= 1;
    MenuCommonInfo->StepMenuBGM();
    MenuDrawParamStep();

    static signed char refresh_cnt = 0;

    refresh_cnt++;

    if (refresh_cnt >= PAL_TIMING(25, 30)) {
        refresh_cnt = 0;
        UserDataRefresh();
    }

    MenuDoubleDrawCheck = false;
    return result;
}

void MenuMainDraw() {
    mgCDrawPrim *prim = {};
    int          next_page = {};

    if (!MenuDoubleDrawCheck) {
        prim = GetMenuPrim();
        prim->offset_x = 0;
        prim->offset_y = 0;
        DrawMenuFillBox(0x80, 0, 0, 0);
        prim->offset_x = 0;
        prim->offset_y = 0;
        menu_drawfunctbl[MenuCommonInfo->now_mode]();

        if (menu_debug_flag != 0) {
            MenuDebugModeDraw();
        }

        MenuPolygonEnvReset();
        MenuMainScene->fade.Draw();
        next_page = MenuCommonInfo->next_mode;

        if (next_page >= 0) {
            if (MenuCommonInfo->now_mode != next_page) {
                MenuCommonInfo->now_mode = next_page;
                MenuCommonInfo->next_mode = -1;
            }
        }

        MenuDoubleDrawCheck = true;
    }
}

int NextMenuInit(int menu, mgCMemory *memory, int *args) {
    int   open_type = {};
    int   opened = {};
    int   dng_no = {};
    char *map_name = {};

    open_type = MenuCommonInfo->open_type;
    opened = true;

    switch (menu) {
        case MENU_MODE_ITEM:
            MenuItemInit(memory, args, open_type);
            break;
        case MENU_MODE_CHARA_CHANGE:
            MenuCharaChangeInit(memory, args, open_type);
            break;
        case MENU_MODE_INVENT:
        case MENU_MODE_INVENT_DIRECT:
            MenuInventInit(memory, args, open_type);
            break;
        case MENU_MODE_DNG_TREE_MAP:
            dng_no = 0;

            if (MenuMainScene != nullptr) {
                dng_no = MenuSaveDataDungeonPtr->stage_id;
            }

            if (TreeMapCallDungeonSubMap != 0) {
                map_name = MenuMainScene->GetMapName(MenuMainScene->active_map);

                if (strcmp(map_name, "s05") == 0) {
                    dng_no = 1;
                }

                if (strcmp(map_name, "d04b01") == 0) {
                    dng_no = 3;
                }
            }

            DngTreeMapInit(memory, args, open_type, dng_no);
            break;
        case MENU_MODE_AQUA:
            MenuAquaInit(memory, args, open_type);
            break;
        case MENU_MODE_WORLD_MOVE:
            WorldMoveInit(memory, args, open_type);
            break;
        case MENU_MODE_MANUAL:
            MenuManualInit(memory, args, open_type);
            break;
        case MENU_MODE_OPTION:
            MenuOptionInit(memory, args, open_type);
            break;
        default:
            opened = false;
            break;
    }

    if (opened) {
        MenuCommonInfo->next_mode = menu;
    } else {
        MenuCommonInfo->next_mode = -1;
    }

    return opened;
}

void MenuCamInit(float roll) {
    std::memmove(MenuDrawEnv->ref, menu_basedgRef, sizeof(float) * 4);
    std::memmove(MenuDrawEnv->pos, menu_basedgCamPos, sizeof(float) * 4);
    MenuDrawEnv->speed = roll;
    MenuDrawEnv->camera.Resume();
}

void MenuWorldTrans();

void MenuPolygonSetEnv() {
    mgGetAmbient(MenuDrawEnv->old_ambient);
    mgSetAmbient(MenuDrawEnv->ambient);
}

void MenuPolygonEnvReset() {
    mgSetAmbient(MenuDrawEnv->old_ambient);
}

char *GetMenuCfgFileName(int index, int unused) {
    int local = {};

    std::snprintf(workchr_1622, sizeof(workchr_1622), "menu/%d/", LanguageCode);
    dc2::text::Append(workchr_1622, dc2::text::View(menu_main_cfgname_1620[index]));
    dc2::log::PrintGame("menu_stack ptr : %p\n", static_cast<void *>(&local));
    return workchr_1622;
}

dc2::text::MessageTable GetMenuMainMessageBuffer() {
    int         size = 0;
    const auto *bytes = AssetDirectoryRead(MenuArg.pack, "allmenu.mes", &size);
    if (bytes == nullptr || size <= 0) {
        return {};
    }
    return dc2::text::MessageTable::Parse({reinterpret_cast<const std::byte *>(bytes), static_cast<std::size_t>(size)});
}

u_char *GetMenuMainIMGPtr() {
    return reinterpret_cast<u_char *>(AssetDirectoryRead(MenuArg.pack, "frametex.json", nullptr));
}

char *GetMenuMainPosCfgBuffer(int *size) {
    return reinterpret_cast<char *>(AssetDirectoryRead(MenuArg.pack, "menu0.cfg.json", size));
}

void SetCommonMenuModeID() {
    int table = {};
    int bit_ctrl = {};
    int i = {};

    table = MenuCommonInfo->open_type;
    bit_ctrl = GetSaveData()->GetBitCtrl();

    if (table == MENU_OPEN_MAIN_TOWN_ITEM_OVER) {
        table = MENU_OPEN_MAIN_TOWN;
    }

    if (table == MENU_OPEN_MAIN_DUNGEON_ITEM_OVER) {
        table = MENU_OPEN_MAIN_DUNGEON;
    }

    if (static_cast<unsigned int>(table) < 2) {
        for (i = 0; i < 8; i++) {
            CommonMenuModeID2[i] = CommonMenuModeID[table][i];

            if (CommonMenuModeID2[i] == MENU_MODE_WORLD_MOVE && (bit_ctrl & MENU_DEBUG_BIT_CTRL_BOOT_TREEMAP)) {
                CommonMenuModeID2[i] = MENU_MODE_DNG_TREE_MAP;
                TreeMapCallDungeonSubMap = true;
            }
        }
    }
}

int *GetCommonMenuModeID() {
    return CommonMenuModeID2;
}

int CursorSaveOptionState() {
    CSaveData *save_data = GetSaveData();
    int        r = 0;

    if (save_data != nullptr) {
        SV_CONFIG_OPTION *config = save_data->GetConfig();
        r = static_cast<u8>(!config->cursor_save);
    }

    return r;
}

void ReturnMenuIntern(int index) {
    char *action = acttbl_1682[index];

    if (MenuAreaBrdForm != nullptr) {
        MenuAreaBrdForm->SetAction(action);
    }

    if (MenuTimeBrdForm != nullptr) {
        MenuTimeBrdForm->SetAction(action);
    }
}

void MenuAreaBoardNameStep() {
    CDC2Mes *message = {};
    float    hours = {};
    float    minutes = {};
    int      day = {};

    if (MenuAreaBrdForm != nullptr) {
        AreaNameItems names = {
            {nullptr, nullptr}
        };
        names.name[0] = MenuAreaName;
        message = MenuDCMsg[1];
        message->MakeMsg(0x32);
        message->SetMsgItemNo(names.name, 1);
        message->GetStrWidth(names.name[0]);
        BoardPosition position = {
            {0, 0}
        };
        MenuAreaBrdForm->GetNextMovePos(position.value);
        LanguageWidths widths = {
            {98, 122, 122, 122, 122, 122, 122, 122, 122}
        };
        message->SetMovePosCenteringGyou(0, position.value[0] + widths.value[LanguageCode],
                                         position.value[1] + 7);

        if (MenuTimeBrdForm != nullptr) {
            hours = static_cast<int>(MenuNowTime);
            minutes = static_cast<int>(60.0f * (MenuNowTime - hours));

            if (minutes < 0.0f) {
                minutes = 0.0f;
            }

            if (59.0f < minutes) {
                minutes = 59.0f;
            }

            day = MenuActiveSaveData->day + 1;

            if (day > 9999) {
                day = 9999;
            }

            MenuTimeBrdForm->SetNumber("\x93\xFA\x8A\xD4", day);

            if (MenuNowMapType == MAP_TYPE_FUTURE || MenuNowMapType == MAP_TYPE_FUTURE_INTERIOR) {
                MenuTimeBrdForm->SetPartDrawFlag("AM", false);
                MenuTimeBrdForm->SetPartDrawFlag("PM", false);
                MenuTimeBrdForm->SetPartDrawFlag("\x8E\x9E", false);
                MenuTimeBrdForm->SetPartDrawFlag("\x95\xAA", false);
                MenuTimeBrdForm->SetPartDrawFlag(";", false);
            } else {
                MenuTimeBrdForm->SetPartDrawFlag("\x96\xA2\x97\x88", false);

                if (LanguageCode == LANG_GERMAN) {
                    MenuTimeBrdForm->SetPartDrawFlag("AM", false);
                    MenuTimeBrdForm->SetPartDrawFlag("PM", false);
                } else if (12.0f <= hours) {
                    MenuTimeBrdForm->SetPartDrawFlag("AM", false);
                    MenuTimeBrdForm->SetPartDrawFlag("PM", true);
                    hours -= 12.0f;
                } else {
                    MenuTimeBrdForm->SetPartDrawFlag("AM", true);
                    MenuTimeBrdForm->SetPartDrawFlag("PM", false);
                }
            }

            if (LanguageCode != LANG_GERMAN && LanguageCode > LANG_JAPANESE && hours == 0.0f) {
                hours = 12.0f;
            }

            MenuTimeBrdForm->SetNumber("\x8E\x9E", static_cast<int>(hours));
            MenuTimeBrdForm->SetNumber("\x95\xAA", static_cast<int>(minutes));
        }
    }
}

short CheckEventDay(int *remaining_hours) {
    int day = GetSaveData()->day;
    int event_index = GetSaveData()->CheckEventDay(day);

    if (event_index < 0) {
        return 0;
    }

    float time = GetSaveData()->now_time;
    int   tour_event = GetSaveData()->CheckNowTourEvent();
    int   tour_type = GetSaveData()->CheckNowTourType();

    if (remaining_hours != nullptr) {
        *remaining_hours = 0;
    }

    int days_into_cycle = event_index % 10;

    if (days_into_cycle > 2) {
        return 0;
    }

    if (tour_event == 0) {
        return 0;
    }

    if (remaining_hours != nullptr) {
        *remaining_hours = (3 - days_into_cycle) * 24 - static_cast<int>(time);
    }

    if (tour_type == 0) {
        return 0;
    }

    if (tour_type == 1) {
        return 1;
    }

    if (tour_type == 2) {
        return 2;
    }

    return 0;
}

void MakeMenuTopic() {
    char text[0x80];
    int  day = {};
    int  height = {};
    int  width = {};

    MenuTopicType = 0;
    MenuTopicAlpha = 0;
    MenuTopicAlphaCalc = 0;
    day = 0;
    MenuTopicType = CheckEventDay(&day);
    std::snprintf(text, sizeof(text), topic_tbl_1777[LanguageCode][MenuTopicType], day);
    TopicFont.SetStr(text);
    TopicFont.CalcDrawWH(TopicFont.str, &width, &height);
    MenuTopicLength = width;
    TopicFontX = 30;
}

void DrawMenuTopic() {
    mgRect<int> box;
    float       x = {};
    float       y = {};
    float       w = {};
    float       h = {};

    if (MenuTopicType <= 0 || MenuNowMapType == MAP_TYPE_FUTURE || MenuNowMapType == MAP_TYPE_FUTURE_INTERIOR) {
        return;
    }

    if (MenuTopicAlphaCalc == 0) {
        CalcMenuAdd(&MenuTopicAlpha, 4, 0x80);
    } else if (MenuTopicAlphaCalc == 1) {
        CalcMenuAdd(&MenuTopicAlpha, -18, 0);
    }

    box.Set(20, 36, 200, 60);

    if (MenuTopicAlpha > 0) {
        mgCTextureManager *manager = &mgTexManager;
        mgCDrawPrim       *prim = GetMenuPrim();
        manager->ReloadTexture(TopicTex->block, (sceVif1Packet *) nullptr);
        SetSpriteEnv(prim, MENU_SPRITE_ENV_TEXTURE);
        prim->Begin(MG_PRIM_SPRITE);
        prim->Texture(TopicTex);
        prim->Color(0x80, 0x80, 0x80, MenuTopicAlpha);
        int title_width = 0x28;

        if (LanguageCode == LANG_GERMAN) {
            title_width = 0x32;
        }

        PrimQuad(prim, 22.0f, 22.0f, mgRect<int>(0x66, 0, title_width, 0xC));
        prim->End();
        manager->ReloadTexture(MenuArg.mes_tex_block, (sceVif1Packet *) nullptr);
        SetSpriteEnv(prim, MENU_SPRITE_ENV_COLOR);
        prim->Begin(MG_PRIM_SPRITE);
        prim->Color(0x2A, 0x22, 0x1E, MenuTopicAlpha * 6 / 10);
        prim->Vertex(box.left - 2, box.top - 2, 0);
        prim->Vertex(box.right + 2, box.bottom + 2, 0);
        prim->End();
        SetMenuScissor(box);
        TopicFontX--;

        if (TopicFontX < 0x1E - MenuTopicLength) {
            TopicFontX = 0xD2;
        }

        TopicFont.alpha = MenuTopicAlpha;
        TopicFont.SetPos(TopicFontX, 0x26);
        TopicFont.DrawDirect(TopicFont.str, TopicFont.pos_x, TopicFont.pos_y);
        ResetMenuScissor();
        menu_maintopic_colortbl_shadow[0][3] = menu_maintopic_colortbl_shadow[2][3] = 64.0f * static_cast<float>(MenuTopicAlpha) / 128.0f;
        prim->Begin(MG_PRIM_TRIANGLE_STRIP);
        h = 24.0f;
        w = 40.0f;
        x = 20.0f;
        y = 36.0f;
        mgRect<float> fill0(x, y, w, h);
        PrimFillRect4(prim, fill0, menu_maintopic_colortbl_shadow[0], menu_maintopic_colortbl_shadow[1], menu_maintopic_colortbl_shadow[2], menu_maintopic_colortbl_shadow[3]);
        prim->End();
        prim->Begin(MG_PRIM_TRIANGLE_STRIP);
        h = 24.0f;
        w = 40.0f;
        x = 162.0f;
        y = 36.0f;
        mgRect<float> fill1(x, y, w, h);
        PrimFillRect4(prim, fill1, menu_maintopic_colortbl_shadow[1], menu_maintopic_colortbl_shadow[0], menu_maintopic_colortbl_shadow[3], menu_maintopic_colortbl_shadow[2]);
        prim->End();
        prim->Begin(MG_PRIM_TRIANGLE_STRIP);
        h = 24.0f;
        w = 90.0f;
        x = 20.0f;
        y = 36.0f;
        mgRect<float> fill2(x, y, w, h);
        PrimFillRect4(prim, fill2, menu_maintopic_colortbl[1], menu_maintopic_colortbl[0], menu_maintopic_colortbl[3], menu_maintopic_colortbl[2]);
        prim->End();
        prim->Begin(MG_PRIM_TRIANGLE_STRIP);
        h = 24.0f;
        w = 90.0f;
        x = 110.0f;
        y = 36.0f;
        mgRect<float> fill3(x, y, w, h);
        PrimFillRect4(prim, fill3, menu_maintopic_colortbl[0], menu_maintopic_colortbl[1], menu_maintopic_colortbl[2], menu_maintopic_colortbl[3]);
        prim->End();
    }
}

int MenuInternInit(mgCMemory *stack, int open_type, int capture) {
    MenuArg.end_code = MENU_END_NONE;

    if (capture != 0) {
        MenuCapture(MenuCommonInfo->tex_block[0], stack, 1);
    }

    int early_game = true;

    if (CheckBitFlagMenu(SAVE_FLAG_EARLY_GAME_DONE) != 0) {
        early_game = false;
    }

    CMenuInterPt = &CMenuInterStatic;
    CMenuInterPt->Initialize(0);

    if (open_type == MENU_OPEN_INVENT) {
        MenuCommonInfo->now_mode = MENU_MODE_MAIN_TOWN;
    } else {
        open_type = GetMenuLoopType();
        CMenuInterPt->mode_list = GetCommonMenuModeID();
        MenuCommonInfo->now_mode = open_type;
    }

    MenuMainImageDataEnter(MenuCommonInfo->tex_block[1]);
    MenuInterMes = new (stack->Alloc(align16_blocks(sizeof(CDC2Mes)) + 2)) CDC2Mes;
    int   script_size = {};
    char *config = GetMenuMainPosCfgBuffer(&script_size);
    char *script = reinterpret_cast<char *>(stack->stack + stack->stack_used) + (stack->stack_size - stack->stack_used) * 16 - 0x32000;
    dc2::memory::CopyTrackedBytes(script, config, script_size);
    MenuDataAnalyze(script, script_size, stack);
    MenuDataAnalyze(quit_row_layout, sizeof(quit_row_layout) - 1, stack);
    AttachMessageForm();
    MenuAreaBrdForm = MenuPosData->GetFormInfo("areaboard");
    MenuTimeBrdForm = MenuPosData->GetFormInfo("timeboard");

    if (early_game) {
        if (MenuTimeBrdForm != nullptr) {
            MenuTimeBrdForm->draw_flag = false;
            MenuTimeBrdForm = nullptr;
        }
    }

    MenuFormMI2 = MenuPosData->GetFormInfo("mi2");
    TopicTex = mgTexManager.GetTexture("mnmain", -1);
    MenuDCMsg[0]->MsgPreset(3);
    MenuDCMsg[1]->MsgPreset(5);
    MenuDCMsg[1]->value_sign = 0;
    MenuDCMsg[1]->value_zero = 1;
    MenuMesForm[0]->draw_flag = true;
    MenuMesForm[1]->draw_flag = true;
    MenuInterMesDrawFlag = false;
    MenuPosData->AttachCommonTexInfo();
    HatumeiMenuOkFlag = false;

    if (0 < MenuUserDataManPtr->GetNumSameItem(ITEM_ID_CAMERA)) {
        HatumeiMenuOkFlag = true;
    }

    ManualMenuOkFlag = false;

    if (0 < MenuUserDataManPtr->GetNumSameItem(ITEM_ID_HELP_RECEIVER)) {
        ManualMenuOkFlag = true;
    }

    if (OmakeFlag == 1) {
        if (GetNowLoopNo() == LOOP_DUNGEON) {
            ManualMenuOkFlag = true;
        }
    }

    WorldMapOkFlag = true;
    DngMoveMenuOkFlag = true;

    if (early_game) {
        WorldMapOkFlag = false;
        DngMoveMenuOkFlag = false;
    }

    if (open_type != MENU_OPEN_INVENT) {
        MenuCommonReadData(stack, fname_1858, 0);
        MenuMainFrameModeSet(MENU_MAIN_FRAME_OPEN, true);
        int icon_count = 0;

        for (int k = 0; 0 <= CMenuInterPt->mode_list[k]; k++) {
            icon_count++;
        }

        MovePoint origin = {50, 40};
        MovePoint pos = {-260, 0};
        MovePoint step = {20, 40};

        for (int icon = 0; icon < icon_count; icon++) {
            auto name = dc2::menu::MainIconName(CMenuInterPt->mode_list[icon]);
            pos.y = origin.y + step.y * icon;
            MenuPosData->SetFormPos(name.data(), &pos.x);
        }

        bool              shown = true;
        bool              hidden = false;
        CMenuPosDataForm *form = MenuPosData->GetFormInfo("mi3");

        if (form != nullptr) {
            if (!HatumeiMenuOkFlag) {
                shown = false;
                hidden = true;
            }

            form->SetPartDrawFlag("mi0", shown);
            form->SetPartDrawFlag("mi1", hidden);
        }

        bool              manual_hidden = {};
        CMenuPosDataForm *manual_form = MenuPosData->GetFormInfo("mi6");

        if (manual_form != nullptr) {
            bool manual_shown = true;
            manual_hidden = false;

            if (!ManualMenuOkFlag) {
                manual_shown = false;
                manual_hidden = true;
            }

            manual_form->SetPartDrawFlag("mi0", manual_shown);
            manual_form->SetPartDrawFlag("mi1", manual_hidden);
        }

        bool              world_hidden = {};
        CMenuPosDataForm *world_form = MenuPosData->GetFormInfo("mi4");

        if (world_form != nullptr) {
            bool world_shown = true;
            world_hidden = false;

            if (!WorldMapOkFlag) {
                world_shown = false;
                world_hidden = true;
            }

            world_form->SetPartDrawFlag("mi0", world_shown);
            world_form->SetPartDrawFlag("mi1", world_hidden);

            if (GetMenuLoopType() == MENU_LOOP_DUNGEON) {
                world_form->draw_flag = false;
            }
        }

        bool              floor_hidden = {};
        CMenuPosDataForm *floor_form = MenuPosData->GetFormInfo("mi9");

        if (floor_form != nullptr) {
            bool floor_shown = true;
            floor_hidden = false;

            if (!DngMoveMenuOkFlag) {
                floor_shown = false;
                floor_hidden = true;
            }

            floor_form->SetPartDrawFlag("mi0", floor_shown);
            floor_form->SetPartDrawFlag("mi1", floor_hidden);

            if (GetMenuLoopType() == MENU_LOOP_TOWN) {
                floor_form->draw_flag = false;
            }
        }
    }

    CMenuInterPt->help_update = true;
    CMenuInterPt->step = MENU_INTER_STEP_OPEN;
    MenuCommonInfo->cursor = -1;
    MenuCommonInfo->AttachFuncData();
    MenuCommonInfo->key_enable = false;

    if (MenuCommonInfo->cursor_form != nullptr) {
        MenuCommonInfo->cursor_form->draw_flag = false;
    }

    MenuCommonInfo->SetWakuType(-1);
    return true;
}

void CMenuInter::Initialize(int unused) {
    step = MENU_INTER_STEP_OPEN;
    select_no = 0;
    select_num = 7;
    mode_list = nullptr;
    bg_read_step = MENU_INTER_BG_READ_WAIT;
    bg_read_wait = 30;
    cursor_jump = true;
    next_mode = -1;
    help_update = false;
}

void MenuCommonBaseDataEnter(mgCMemory *pallet_memory, u_int *pack, int pack_size, int block);

void MenuBaseTextureReEnter();

void CMenuInter::InitEnd() {
    int                base_block = MenuCommonInfo->tex_block[1];
    mgCTextureManager *manager = &mgTexManager;
    dc2::io::FileRead  base_data = dc2::io::FindBackgroundRead(0);

    if (static_cast<bool>(base_data)) {
        MenuCommonBaseDataEnter(&MenuMainStack, reinterpret_cast<u_int *>(base_data.Bytes().data()), base_data.Size(), base_block);
        help_update = true;
        MenuMainStack.Align64();
        int remain = MenuMainStack.stGetRest();
        MenuMainStack_Next.stShareBuffer(MenuMainStack, std::span(MenuMainStack.stGetTop(), static_cast<std::size_t>(remain)));
    }

    MenuCommonInfo->cursor = 0;
    step = MENU_INTER_STEP_SELECT;
    MenuCommonInfo->key_enable = true;
    CMenuPosDataForm *cursor_form = MenuCommonInfo->cursor_form;

    if (cursor_form != nullptr) {
        cursor_form->draw_flag = true;
    }

    MenuCommonInfo->CursorFadeIn(10.0f, 1);
    MenuCommonInfo->SetWakuType(-1);
    CMenuPosDataForm *board = MenuPosData->GetFormInfo("mi00");

    if (board != nullptr) {
        int pos[2] = {static_cast<int>(board->x - 30.0f), static_cast<int>(4.0f + board->y)};
        SetFormPoint(MenuCommonInfo->cursor_form, static_cast<int>(board->x - 30.0f), static_cast<int>(4.0f + board->y));
        MenuCommonInfo->cursor_form->SetNextMovePos(pos, 2);
        CMenuPosDataForm *next_form = MenuPosData->GetFormInfo("cur_waku0");

        if (next_form != nullptr) {
            pos[0] = static_cast<int>(board->x);
            pos[1] = static_cast<int>(4.0f + board->y);
            SetFormPoint(next_form, static_cast<int>(board->x), static_cast<int>(4.0f + board->y));
            next_form->SetNextMovePos(pos, 2);
        }
    }

    ReturnMenuIntern(0);
    MenuEtcInfo.tex_block = MenuArg.mes_tex_block;
    MenuEtcInfo.tex = manager->GetTexture("mnmain", -1);
}

void CMenuInter::PushOk() {
    int mode = mode_list[select_no];
    MenuCommonInfo->SetWakuType(-1);
    int show_message = false;
    int message_no = -1;
    int enable = true;

    switch (mode) {
        case MENU_MODE_MANUAL:
            if (!ManualMenuOkFlag) {
                enable = false;
            }

            break;
        case MENU_MODE_INVENT:
            if (!HatumeiMenuOkFlag) {
                enable = false;
            }

            break;
        case MENU_MODE_ITEM:
        case MENU_MODE_CHARA_CHANGE:
        case MENU_MODE_AQUA:
        case MENU_MODE_OPTION:
            break;
        case MENU_MODE_QUIT:
            show_message = true;
            message_no = std::to_underlying(QuitMessage::Question);
            enable = false;
            break;
        case MENU_MODE_WORLD_MOVE:
            if (MenuNowMapType == MAP_TYPE_FUTURE || MenuNowMapType == MAP_TYPE_FUTURE_INTERIOR) {
                show_message = true;
                message_no = 0x28;

                if (CheckBitFlagMenu(SAVE_FLAG_WORLD_MAP_2) == 1) {
                    if (CheckBitFlagMenu(SAVE_FLAG_CHAPTER_8) == 0) {
                        message_no = 0x2E;
                    }
                }

                enable = false;
            } else if (!WorldMapOkFlag) {
                enable = false;
            } else if (MenuActiveSaveData->GetBitCtrl() & MENU_DEBUG_BIT_CTRL_NO_MOVE) {
                show_message = enable;
                message_no = 0x2A;
                enable = false;
            } else {
                MenuMainScene->fade.FadeOut(0x28, 0.0f, 0.0f, 0.0f);
            }

            break;
        case MENU_MODE_DNG_TREE_MAP:
            if (!DngMoveMenuOkFlag) {
                enable = false;
            } else if (MenuActiveSaveData->GetBitCtrl() & MENU_DEBUG_BIT_CTRL_NO_MOVE) {
                show_message = enable;
                message_no = 0x2A;
                enable = false;
            } else {
                MenuMainScene->fade.FadeOut(0x28, 0.0f, 0.0f, 0.0f);
            }

            break;
        default:
            enable = false;
            break;
    }

    if (show_message) {
        step = MENU_INTER_STEP_MESSAGE;
        MenuInterMes->Init();
        MenuInterMes->SetMessData(GetSystemMesBuffer(), GetMenuMainMessageBuffer());
        MenuInterMes->MsgPreset(mode == MENU_MODE_QUIT ? MENU_SCRIPT_MES_YESNO : MENU_SCRIPT_MES_GENERAL);

        if (mode == MENU_MODE_QUIT) {
            MenuInterMes->SetMsgCursor(1); // Starts on No.
        }

        MenuInterMes->MakeMsg(message_no);
        MenuInterMes->SetAbsPos(5);
        MenuInterMesDrawFlag = true;
        CMenuKeyFunc *common = MenuCommonInfo;

        if (common->cursor_form != nullptr) {
            common->cursor_form->draw_flag = false;
        }
    }

    if (enable) {
        next_mode = mode;
        MenuCommonInfo->key_enable = false;
        MenuCommonInfo->CursorFadeOut(1.0f, 0);
        MenuSePlay(SYSTEM_SE_WINDOW);
        bg_read_wait = 0;
        CMenuPosDataForm *form = MenuFormMI2;

        if (form != nullptr) {
            form->rate_x = 4.0f;
            form->rate_y = 4.0f;

            if (next_mode == MENU_MODE_CHARA_CHANGE) {
                CMenuPosDataForm *current = MenuFormMI2;
                current->rate_x = 4.0f;
                current->rate_y = 12.0f;
            }
        }

        if (next_mode != MENU_MODE_DNG_TREE_MAP && next_mode != MENU_MODE_WORLD_MOVE) {
            ReturnMenuIntern(1);
            MenuTopicAlphaCalc = 1;
        }
    } else {
        next_mode = -1;
        MenuCommonInfo->next_mode = -1;
        MenuSePlay(SYSTEM_SE_CANCEL);
    }
}

int CMenuInter::ReadBGTexture(int bg_no, int restart) {
    char   name[0x80];
    char **entry = {};

    if (restart != 0) {
        bg_read_wait = 30;
        bg_read_step = MENU_INTER_BG_READ_WAIT;
    }

    if (0 < bg_read_wait) {
        bg_read_wait -= 1;
    }

    if (bg_read_step == MENU_INTER_BG_READ_WAIT && bg_read_wait <= 0) {
        BreakReadBG();
        StartReadBG();
        MenuMainStack_Next.stClearUsed();
        MenuMainStack_Next.stSetLocked(false);
        entry = &filetbl_2141[bg_no - MENU_MODE_ITEM];

        if (strlen(*entry) != 0) {
            unsigned int size = {};
            dc2::text::Copy(name, dc2::text::View(*entry));
            size = LoadFileMenu(
                name, dc2::memory::RemainingBytes(MenuMainStack_Next), MENU_FILE_LOAD_BG);
            MenuMainStack_Next.Alloc(align16_blocks(size));
            bg_read_step = MENU_INTER_BG_READ_BUSY;
        } else {
            MenuMainStack_Next.stClearUsed();
            MenuMainStack_Next.stSetLocked(false);
            bg_read_step = MENU_INTER_BG_READ_DONE;
        }
    } else if (bg_read_step == MENU_INTER_BG_READ_BUSY) {
        ReadBG();

        if (ReadBGSync() == 0) {
            bg_read_step = MENU_INTER_BG_READ_DONE;
        }
    }

    return bg_read_step == MENU_INTER_BG_READ_DONE;
}

int MenuInternSelectKey() {
    int  result = 0;
    int  select_key = MenuCommonInfo->CheckSelectKey();
    int  push = MenuCommonInfo->CheckPushButton();
    int  old_select = CMenuInterPt->select_no;
    char moved = false;

    if (CMenuInterPt->step == MENU_INTER_STEP_MESSAGE) {
        select_key = 0;
    }

    int direction = 0;

    if (select_key & MENU_SELECT_KEY_UP) {
        direction -= 1;
    }

    if (select_key & MENU_SELECT_KEY_DOWN) {
        direction += 1;
    }

    if (MenuKeySelectCheck(direction, &CMenuInterPt->select_no, nullptr, 0, CMenuInterPt->select_num, CMenuInterPt->select_num, MENU_CURSOR_LIMIT_WRAP) != 0 &&
        CMenuInterPt->step == MENU_INTER_STEP_SELECT) {
        moved = true;
        MenuSePlay(SYSTEM_SE_CURSOR);
        CMenuInterPt->help_update = moved;
    }

    int *mode_list = CMenuInterPt->mode_list;
    int  closing = false;

    if (CMenuInterPt->step == MENU_INTER_STEP_CLOSE) {
        closing = true;
    }

    int mode = -1;

    if (CMenuInterPt->select_no >= 0) {
        mode = mode_list[CMenuInterPt->select_no];
    }

    int next_mode = CMenuInterPt->next_mode;

    if (next_mode == MENU_MODE_CHARA_CHANGE || next_mode == MENU_MODE_DNG_TREE_MAP || next_mode == MENU_MODE_WORLD_MOVE) {
        closing = false;
    }

    if ((next_mode != MENU_MODE_DNG_TREE_MAP && next_mode != MENU_MODE_WORLD_MOVE) || GetMenuMainFrameEndFlag() == 0) {
        MenuPosData->StepMainMenuIconMove(mode_list, mode, closing);
    }

    CMenuPosDataForm *icon_form = MenuPosData->GetFormInfo(dc2::menu::MainIconName(mode).data());

    if (old_select != CMenuInterPt->select_no && abs(old_select - CMenuInterPt->select_no) > 1) {
        CMenuInterPt->cursor_jump = true;
    }

    if (icon_form != nullptr) {
        MovePoint pos = {0, 0};
        pos.x = static_cast<int>(icon_form->x - 42.0f);
        pos.y = static_cast<int>(icon_form->y);
        MenuCommonInfo->MenuPosStep(&pos.x, nullptr);

        if (CMenuInterPt->cursor_jump != 0) {
            SetCursorPos(MenuCommonInfo, &pos.x);
            CMenuInterPt->cursor_jump = false;
        }
    }

    MenuCommonInfo->SetWakuType(-1);

    if (CMenuInterPt->help_update != 0) {
        if (CMenuInterPt->select_no >= 0) {
            mode = mode_list[CMenuInterPt->select_no];
            int message = mode + 10;

            if ((mode == MENU_MODE_INVENT && !HatumeiMenuOkFlag) || (mode == MENU_MODE_MANUAL && !ManualMenuOkFlag) ||
                (mode == MENU_MODE_WORLD_MOVE && !WorldMapOkFlag) || (mode == MENU_MODE_DNG_TREE_MAP && !DngMoveMenuOkFlag)) {
                message = 30;
            }

            if (mode == MENU_MODE_QUIT) {
                message = std::to_underlying(QuitMessage::Help);
            }

            MenuDCMsg[0]->MakeMsg(message);
        }

        CMenuInterPt->help_update = false;
    }

    int frame_end = GetMenuMainFrameEndFlag();

    switch (CMenuInterPt->step) {
        case MENU_INTER_STEP_OPEN:
            if (frame_end != 0 && ReadBGSync() == 0) {
                CMenuInterPt->InitEnd();
                SetMenuFrameRate(1);
            }

            break;
        case MENU_INTER_STEP_CLOSE:
            if (next_mode == MENU_MODE_QUIT) {
                // The town and dungeon loops end on this flag and lead to the title.
                result = MenuMainScene->fade.FadeCheck();
                MenuMainScene->exit_flag = result;
            } else if (frame_end != 0) {
                result = 1;
            }

            break;
        case MENU_INTER_STEP_MESSAGE:
            MenuInterMes->StepMsg();

            if (mode == MENU_MODE_QUIT) {
                push = MenuInterMes->YesNoCursor2(0);
            }

            if (push != 0) {
                MenuSePlay(SYSTEM_SE_DECIDE);
                MenuInterMesDrawFlag = false;
                CMenuInterPt->step = MENU_INTER_STEP_SELECT;

                if (MenuCommonInfo->cursor_form != nullptr) {
                    MenuCommonInfo->cursor_form->draw_flag = true;
                }

                if (mode == MENU_MODE_QUIT && push == MES_YESNO_YES) {
                    CMenuInterPt->step = MENU_INTER_STEP_CLOSE;
                    CMenuInterPt->next_mode = mode;
                    MenuCommonInfo->key_enable = false;
                    MenuMainScene->fade.FadeOut(0x28, 0.0f, 0.0f, 0.0f);
                }
            }

            break;
        default:
            if (mode >= 0) {
                CMenuInterPt->ReadBGTexture(mode, moved);
                next_mode = CMenuInterPt->next_mode;

                if (next_mode >= 0 && CMenuInterPt->bg_read_step >= MENU_INTER_BG_READ_DONE) {
                    if ((next_mode != MENU_MODE_DNG_TREE_MAP && next_mode != MENU_MODE_WORLD_MOVE) ||
                        ((next_mode == MENU_MODE_DNG_TREE_MAP || next_mode == MENU_MODE_WORLD_MOVE) &&
                         MenuMainScene->fade.FadeCheck() != 0)) {
                        MenuMainStack_Next.Align64();

                        if (NextMenuInit(CMenuInterPt->next_mode, &MenuMainStack_Next, &MenuCommonInfo->tex_block[3]) != 0) {
                            if (CMenuInterPt->next_mode != MENU_MODE_DNG_TREE_MAP && CMenuInterPt->next_mode != MENU_MODE_WORLD_MOVE) {
                                MenuSePlay(SYSTEM_SE_PAGE);
                            }
                        }

                        CMenuInterPt->next_mode = -1;
                    }
                }
            }

            if (menu_debug_flag != 0) {
                if (GamePad__2.Down(PAD_CIRCLE) != 0) {
                    MenuActiveSaveData->day += 1;
                    MenuSePlay(SYSTEM_SE_DECIDE);
                }

                if (GamePad__2.Down(PAD_CROSS) != 0) {
                    MenuActiveSaveData->SetBitFlag(SAVE_FLAG_EARLY_GAME_DONE, 1);
                }

                if (GamePad__2.Down(PAD_TRIANGLE) != 0) {
                    MenuActiveSaveData->SetBitFlag(SAVE_FLAG_EARLY_GAME_DONE, 1);
                    MenuActiveSaveData->SetBitFlag(SAVE_FLAG_FISHING_CONTEST_UNLOCKED, 1);
                    MenuActiveSaveData->SetBitFlag(SAVE_FLAG_FINNY_FRENZY_UNLOCKED, 1);
                    MenuActiveSaveData->ForceBootTour(MenuActiveSaveData->day, 1);
                }

                GamePad__2.Down(PAD_SQUARE);
                return 0;
            }

            switch (push) {
                case MENU_PUSH_BUTTON_DECIDE:
                case MENU_PUSH_BUTTON_TRIANGLE:
                case MENU_PUSH_BUTTON_SQUARE:
                    CMenuInterPt->PushOk();
                    break;
                case MENU_PUSH_BUTTON_CANCEL:
                    CMenuInterPt->step = MENU_INTER_STEP_CLOSE;
                    CMenuInterPt->select_no = -1;
                    MenuTopicAlphaCalc = 1;
                    MenuCommonInfo->key_enable = false;
                    MenuCommonInfo->cursor = -1;
                    MenuCommonInfo->SetWakuType(-1);

                    if (MenuCommonInfo->cursor_form != nullptr) {
                        MenuCommonInfo->cursor_form->draw_flag = false;
                    }

                    ReturnMenuIntern(1);
                    MenuMainFrameModeSet(MENU_MAIN_FRAME_CLOSE, true);
                    MenuMesForm[0]->SetAction("\x8A\x4F\x82\xD6");
                    MenuSePlay(SYSTEM_SE_CANCEL);
                    break;
            }

            break;
    }

    MenuPosData->FormStep();
    return result;
}

void MenuInternSelectDraw() {
    MenuPosData->FormDraw();

    if (MenuInterMesDrawFlag != 0 && MenuInterMes != nullptr) {
        mgTexManager.ReloadTexture(MenuArg.mes_tex_block, (sceVif1Packet *) nullptr);
        MenuInterMes->DrawMsg();
    }

    DrawMenuTopic();

    if (menu_debug_flag != 0) {
        DrawMenuFillBox(360.0f, 60.0f, static_cast<float>(mgScreenWidth - 360), 80.0f, 0x40, 0, 0, 0);
        CMenuFont font;
        char      text[0x100];
        text[0] = 0;
        int bit_ctrl = MenuActiveSaveData->GetBitCtrl();

        if (bit_ctrl & MENU_DEBUG_BIT_CTRL_NO_MOVE) {
            dc2::text::Append(text, dc2::text::View("Not Move\n"));
        }

        if (bit_ctrl & MENU_DEBUG_BIT_CTRL_NO_GEORAMA) {
            dc2::text::Append(text, dc2::text::View("Not Georama\n"));
        }

        if (bit_ctrl & MENU_DEBUG_BIT_CTRL_NO_FISHING) {
            dc2::text::Append(text, dc2::text::View("Not Fishing\n"));
        }

        if (bit_ctrl & MENU_DEBUG_BIT_CTRL_ATRA_OFF) {
            dc2::text::Append(text, dc2::text::View("Atra OFF\n"));
        }

        if (bit_ctrl & MENU_DEBUG_BIT_CTRL_BOOT_TREEMAP) {
            dc2::text::Append(text, dc2::text::View("Boot Treemap\n"));
        }

        if (bit_ctrl == 0) {
            dc2::text::Copy(text, dc2::text::View("\x89\xBD\x82\xE0\x8B\xD6\x8E~\n\x82\xB3\x82\xEA\x82\xC4\x82\xA2\x82\xDC\x82\xB9\x82\xF1"));
        }

        font.DrawDirect(text, 360, 60);
        DrawMenuFillBox(300.0f, 350.0f, 190.0f, 60.0f, 0x40, 0, 0, 0);
        font.DrawDirect("\x81\x9B:Add Day\n\x81~:View Opening\n\x81\xA2\x81"
                        "FBoot FishEvent",
                        300, 350);
    }
}

void CopyActiveItemAndWeapon(int chara_no, int unused) {
    mgCTexture *textures[2];

    mgCTextureManager *manager = &mgTexManager;
    textures[0] = manager->GetTexture("icon_dmy1", -1);
    textures[1] = manager->GetTexture("icon_dmy2", -1);

    if (textures[0] == nullptr || textures[1] == nullptr) {
        return;
    }

    CopyActiveIconTexture(textures, chara_no, nullptr);
    manager->ReloadTexture(-1, (sceVif1Packet *) nullptr);
}

int CopyActiveIconTexture(mgCTexture **textures, int chara_no, u_int *unused);

void MenuDebugModeDraw() {

    float margin = 6.0f, width = 110.0f, height = 24.0f;
    mgTexManager.ReloadTexture(MenuArg.mes_tex_block, (sceVif1Packet *) nullptr);
    DrawMenuFillBox(margin, margin, width, height, 0x5C, 0, 0, 0);
    CMenuFont menu_font;
    menu_font.SetStr("MenuDebugMode");
    menu_font.SetPos(6, 6);
    menu_font.DrawDirect(menu_font.str, menu_font.pos_x, menu_font.pos_y);
}

void BookshelfMessageMake(ClsMes *message, int base_window, int item_no, int monster_no) {

    int   photos[5];
    char  name[0x80];
    int   window_no = {};
    short chara = {};

    if (message != nullptr) {
        window_no = 0;
        chara = GetUserDataMan()->active_chr_no;

        if (chara == USER_CHARA_MAX) {
            window_no = 0xBBB;

            if (0 < item_no) {
                CheckItemTable(item_no, photos);
                GetPhotoNameStr(photos[0], name);
                dc2::text::Copy(message->name[0], dc2::text::View(name));
                GetPhotoNameStr(photos[1], name);
                dc2::text::Copy(message->name[1], dc2::text::View(name));
                GetPhotoNameStr(photos[2], name);
                dc2::text::Copy(message->name[2], dc2::text::View(name));
                window_no = base_window + 0xBB8;
            }
        }

        if (chara == USER_CHARA_MONICA) {
            window_no = base_window + 0xBC5;

            if (0 <= monster_no) {
                char *monster_name = {};
                char *monster_text = {};

                if (monster_no > 9) {
                    monster_no = 0;
                }

                int message_no = monster_table[monster_no].message_no;
                monster_name = GetMonsterName(monster_table[monster_no].name_no);
                monster_text = GetItemMessage(message_no);

                if (monster_name != nullptr) {
                    dc2::text::Copy(message->name[0], dc2::text::View(monster_name));
                }

                if (monster_text != nullptr) {
                    dc2::text::Copy(message->name[1], dc2::text::View(monster_text));
                }

                window_no = base_window + 0xBC2;

                if (monster_no == 8 || monster_no == 1) {
                    window_no += 10;
                }
            }
        }

        message->MakeMesWin(window_no);
    }
}

namespace {
int MenuInitCore(MENU_INIT_ARG *arg) {
    /**
     * Directions of the menu lighting sources.
     */
    static float light[4][4] = {
        {0.0f,  0.0f, 0.0f, 0.0f},
        {0.5f,  0.8f, 0.0f, 0.0f},
        {0.75f, 0.6f, 0.0f, 0.0f},
        {0.0f,  0.0f, 0.0f, 0.0f},
    };
    /**
     * Colors of the menu lighting sources.
     */
    static float lightcolor[4][4] = {
        {90.0f, 90.0f, 90.0f, 64.0f},
        {0.0f,  0.0f,  0.0f,  0.0f },
        {0.0f,  0.0f,  0.0f,  0.0f },
        {0.0f,  0.0f,  0.0f,  0.0f },
    };
    MENU_INIT_ARG *init_arg = arg;

    if (arg == nullptr) {
        init_arg = &MenuArg;
    }

    SetMenuFrameRate(1);
    old_light_menu = mgActiveLighting(3, 0);
    mgInitActiveLighting();
    SetMenuKeyCtrlEnv(0);
    PauseEnable(0);
    DisablePadReset(1);
    menu_debug_flag = 0;
    if (init_arg->stack == nullptr) {
        return -1;
    }
    const auto menu_storage = dc2::memory::RemainingBytes(*init_arg->stack);
    if (menu_storage.empty() || !MenuMainStack.stShareBuffer(*init_arg->stack,
                                                             std::span(reinterpret_cast<u_long128 *>(menu_storage.data()), menu_storage.size() / sizeof(u_long128)))) {
        return -1;
    }
    MenuMainStack_Next.stReset();
    MENU_DRAW_ENV *draw_env = new (MenuMainStack.Alloc(align16_blocks(sizeof(MENU_DRAW_ENV)) + 2)) MENU_DRAW_ENV;
    MenuDrawEnv = draw_env;
    draw_env->camera.Resume();
    MenuCamInit(1.0f);
    MenuDrawEnv->projection = 800.0f;
    MenuDrawEnv->old_projection = mgGetProjection();
    MenuDrawEnv->ambient[0] = 80.0f;
    MenuDrawEnv->ambient[1] = 80.0f;
    MenuDrawEnv->ambient[2] = 80.0f;
    MenuDrawEnv->ambient[3] = 128.0f;
    mgSetLight(light, lightcolor);
    MenuPosData = new (MenuMainStack.Alloc(align16_blocks(sizeof(CMenuPosDataManage)) + 2)) CMenuPosDataManage;
    MenuPosData->InitializeCMenuPosDataManage();
    CMenuKeyFunc *common = new (MenuMainStack.Alloc(align16_blocks(sizeof(CMenuKeyFunc)) + 2)) CMenuKeyFunc;
    MenuCommonInfo = common;
    MenuCommonInfo->key_enable = false;
    MenuCommonInfo->now_mode = 0;
    std::ranges::fill(MenuCommonInfo->tex_block, 0);
    auto *sound_storage = MenuMainStack.Alloc(0x140);
    MenuSoundBuffer.stSetChildBuffer(MenuMainStack, sound_storage, 0x140);
    MenuSePlayUsedFlag = 0;
    MenuCommonInfo->user_data = MenuArg.user_data;
    MenuPrevEndCode = MenuArg.end_code;
    MenuArg.end_code = MENU_END_NONE;
    MenuCommonInfo->pack = init_arg->pack;
    MenuCommonInfo->pack_size = init_arg->pack_size;
    mgCTextureManager *texture_manager = &mgTexManager;

    for (int i = 0; i < init_arg->tex_block_num && i < 16; i++) {
        MenuCommonInfo->tex_block[i] = init_arg->tex_block_top + i;
        texture_manager->DeleteBlock(MenuCommonInfo->tex_block[i]);
    }

    MenuCommonInfo->tex_block_end = -1;
    MenuBGTextureBlock = -1;
    MenuItemIconTextureBlock = -1;
    MenuCommonInfo->open_type = init_arg->open_type;
    MorattaStack = MenuArg.base_chara_stack;
    CUserDataManager *user = {};
    MenuActiveSaveData = GetSaveData();
    MenuUserDataManPtr = nullptr;
    MenuConfigPtr = nullptr;
    MenuSystemDataPtr = nullptr;
    MenuSaveDataDungeonPtr = nullptr;
    MenuFishAquarium = nullptr;

    if (MenuActiveSaveData != nullptr) {
        user = &MenuActiveSaveData->user_data;
        MenuUserDataManPtr = user;
        MenuConfigPtr = MenuActiveSaveData->GetConfig();
        CMenuSystemData *const &system = &MenuActiveSaveData->menu_system_data;
        MenuSystemDataPtr = system;
        CSaveDataDungeon *const &dungeon = &MenuActiveSaveData->save_dungeon;
        MenuSaveDataDungeonPtr = dungeon;
        CFishAquarium *const &aquarium = &user->aquarium;
        int                   active_chara_no = user->active_chr_no;
        MenuFishAquarium = aquarium;
        MenuArg.active_chara_no = active_chara_no;
    }

    MenuCommonInfo->user_data = MenuUserDataManPtr;
    MenuMainScene = GetMainScene();
    MenuNowMapNo = MenuMainScene->GetNowMapNo();
    MenuNowMapType = GetMapType(MenuNowMapNo);
    CCharacter2 *chara = MenuMainScene->GetCharacter(0);

    if (chara != nullptr) {
        chara->GetPosition(menu_old_chara_position);
        chara->GetRotation(menu_old_chara_rotation);
    }

    UserDataRefresh();
    MenuNowTime = MenuMainScene->time;
    MakeMenuTopic();

    if (CheckBitFlagMenu(SAVE_FLAG_MENU_TIME_FORCED_OFF) == 0) {
        if (CheckBitFlagMenu(SAVE_FLAG_MENU_TIME_EVENING) == 1) {
            MenuNowTime = 18.25f;
            int event = CheckShortFlagMenu(5);

            if (event == 1) {
                MenuNowTime = 20.92f;
            }

            if (event == 2) {
                MenuNowTime = 21.25f;
            }

            if (event == 3) {
                MenuNowTime = 21.5f;
            }
        } else {
            if (CheckBitFlagMenu(SAVE_FLAG_MENU_TIME_MIDNIGHT) == 1) {
                MenuNowTime = 0.0f;
            }

            if (CheckBitFlagMenu(SAVE_FLAG_MENU_TIME_1AM) == 1) {
                MenuNowTime = 1.0f;
            }
        }
    }

    MenuBGMVolume_Save = MenuMainScene->GetVolBGM();
    MenuAreaName = GetMapTitle(MenuNowMapNo);

    if (MenuNowMapNo == 10) {
        int map = MenuMainScene->now_sub_map_no;

        if (map < 0) {
            map = 10;
        }

        MenuAreaName = GetMapTitle(map);
    }

    SndPortVol_Enemy = sndGetPortVol(SND_PORT_ENEMY);
    sndSetPortVol(SND_PORT_ENEMY, 0.0f);
    MenuPrim->Initialize(nullptr, nullptr);
    mgCDrawPrim *prim = MenuPrim;
    prim->offset_x = 0;
    prim->offset_y = 0;
    const auto system_messages = GetSystemMesBuffer();
    const auto menu_messages = GetMenuMainMessageBuffer();

    for (int i = 0; i < 9; i++) {
        MenuMainStack.Align64();
        MenuDCMsg[i] = new (MenuMainStack.Alloc(align16_blocks(sizeof(CDC2Mes)) + 2)) CDC2Mes;
        CDC2Mes *message = MenuDCMsg[i];
        message->Init();
        message->texture_block = MenuArg.mes_tex_block;
        message->buff = nullptr;
        message->SetMessData(system_messages, menu_messages);
    }

    InitSpectolRasterTable(&MenuMainStack);
    MenuCursorReverseFlag = 0;
    MenuUserParam.AttachInfo();
    MenuItemUse.Initialize();
    MenuAreaBrdForm = nullptr;
    MenuTimeBrdForm = nullptr;
    TopicTex = nullptr;
    InitMenuEtcSpecialFlag();
    SetModeMenuDrawItemBoard(MENU_ITEM_BOARD_BAG);
    TreeMapSaveFlag = false;
    TreeMapCallDungeonSubMap = false;
    TreeMapCalledWorldMap = false;
    int *texture_blocks = MenuCommonInfo->tex_block;
    MenuMainStack.Align64();
    mgCMemory *menu_stack = &MenuMainStack;
    ItemOverFlowCheckFlag = false;

    if (CheckItemOver() > 0 && (MenuCommonInfo->open_type == MENU_OPEN_MAIN_TOWN || MenuCommonInfo->open_type == MENU_OPEN_MAIN_DUNGEON)) {
        MenuCommonInfo->open_type += MENU_OPEN_ITEM_OVER;
        ItemOverFlowCheckFlag = true;
    }

    MenuLoopType = MENU_LOOP_TOWN;

    if (MenuCommonInfo->open_type == MENU_OPEN_MAIN_DUNGEON || MenuCommonInfo->open_type == MENU_OPEN_MAIN_DUNGEON_ITEM_OVER ||
        MenuCommonInfo->open_type == MENU_OPEN_CHARA_CHANGE_DUNGEON || MenuCommonInfo->open_type == MENU_OPEN_MAIN_CHARA_BG_DUNGEON) {
        MenuLoopType = MENU_LOOP_DUNGEON;
    }

    SetCommonMenuModeID();
    int sound = -1;
    CMenuInterPt = nullptr;
    MenuInterMesDrawFlag = false;
    MenuInterMes = nullptr;

    switch (MenuCommonInfo->open_type) {
        case MENU_OPEN_MAIN_TOWN:
        case MENU_OPEN_MAIN_DUNGEON:
            sound = SYSTEM_SE_DECIDE;
            MenuInternInit(menu_stack, MenuCommonInfo->open_type, true);
            break;
        case MENU_OPEN_GEORAMA:
            sound = SYSTEM_SE_DECIDE;
            MenuGeoramaInit(menu_stack, MenuCommonInfo->open_type);
            break;
        case MENU_OPEN_DNG_TREE_MAP:
            TreeMapSaveNum = 0;
            TreeMapSaveFlag = true;
            MenuCommonInfo->now_mode = MENU_MODE_DNG_TREE_MAP;
            DngTreeMapInit(menu_stack, texture_blocks, MenuCommonInfo->open_type, MenuArg.param[0]);
            break;
        case MENU_OPEN_CHARA_CHANGE:
        case MENU_OPEN_CHARA_CHANGE_DUNGEON:
            MenuInternInit(menu_stack, MenuCommonInfo->open_type, false);

            while (ReadBGSync() != 0) {
            }

            CMenuInterPt->InitEnd();
            ReturnMenuIntern(1);
            NextMenuInit(MENU_MODE_CHARA_CHANGE, &MenuMainStack_Next, &texture_blocks[3]);
            MenuCommonInfo->now_mode = MENU_MODE_CHARA_CHANGE;
            MenuMainScene->fade.FadeIn(30);
            break;
        case MENU_OPEN_SHOP:
            MenuShopInit(menu_stack, texture_blocks, MENU_OPEN_SHOP);
            break;
        case MENU_OPEN_USE_ITEM:
            sound = SYSTEM_SE_DECIDE;
            [[fallthrough]];
        case MENU_OPEN_USE_ITEM_B:
            MenuScreenBlackBeltSet(0);
            MenuCommonInfo->now_mode = MENU_MODE_ITEM_SELECT;
            MenuItemSelectInit(menu_stack, texture_blocks, MenuCommonInfo->open_type);
            break;
        case MENU_OPEN_INVENT:
            sound = SYSTEM_SE_DECIDE;
            MenuInternInit(menu_stack, MenuCommonInfo->open_type, true);
            NextMenuInit(MENU_MODE_INVENT_DIRECT, menu_stack, &texture_blocks[3]);
            MenuCommonInfo->now_mode = MENU_MODE_INVENT_DIRECT;
            break;
        case MENU_OPEN_CHAPTER:
            MenuCommonInfo->now_mode = MENU_MODE_CHAPTER;
            MenuChapterInit(menu_stack, texture_blocks, MENU_OPEN_CHAPTER, MenuArg.param[0]);
            break;
        case MENU_OPEN_SAVE:
        case MENU_OPEN_TITLE_SAVE:
            SetDngTreeFlag(0);

            if (MenuCommonInfo->open_type == MENU_OPEN_SAVE) {
                SaveMapInfo(-1);
                NowProgramLoopNo = GetNowLoopNo();
                MenuCommonInfo->now_mode = MENU_MODE_SAVE;
            }

            if (MenuCommonInfo->open_type == MENU_OPEN_TITLE_SAVE) {
                MenuCommonInfo->now_mode = MENU_MODE_TITLE_SAVE;
            }

            MenuSaveInit(menu_stack, texture_blocks, MenuCommonInfo->open_type);
            break;
        case MENU_OPEN_SUBGAME_SAVE:
        case MENU_OPEN_TITLE_SUBGAME_SAVE:
            MenuCommonInfo->now_mode = MENU_MODE_SUBGAME_SAVE;
            SubGameSaveInit(menu_stack, texture_blocks, MenuCommonInfo->open_type);
            break;
        case MENU_OPEN_REMOVAL:
            MenuScreenBlackBeltSet(0);
            MenuRemovalInit(menu_stack, texture_blocks);
            MenuCommonInfo->now_mode = MENU_MODE_REMOVAL;
            break;
        case MENU_OPEN_WORLD_MOVE:
        case MENU_OPEN_WORLD_MOVE_B:
            WorldMoveInit(menu_stack, texture_blocks, MenuCommonInfo->open_type);
            MenuCommonInfo->now_mode = MENU_MODE_WORLD_MOVE;
            break;
        case MENU_OPEN_NAME_REGIST:
            Nameregi_Target.target = 2;
            NameRegistInit(menu_stack, texture_blocks, MenuCommonInfo->open_type);
            MenuCommonInfo->now_mode = MENU_MODE_NAME_REGIST;
            break;
        case MENU_OPEN_GYORACE_FISH_SEL:
            MenuScreenBlackBeltSet(0);
            sound = SYSTEM_SE_DECIDE;
            MenuGyoraceFishSelInit(menu_stack, texture_blocks, MenuCommonInfo->open_type);
            MenuCommonInfo->now_mode = MENU_MODE_GYORACE_FISH_SEL;
            break;
        case MENU_OPEN_MAIN_TOWN_ITEM_OVER:
        case MENU_OPEN_MAIN_DUNGEON_ITEM_OVER:
            MenuInternInit(menu_stack, MenuCommonInfo->open_type, false);

            while (ReadBGSync() != 0) {
            }

            CMenuInterPt->InitEnd();
            CMenuInterPt->ReadBGTexture(MENU_MODE_ITEM, true);

            while (CMenuInterPt->ReadBGTexture(MENU_MODE_ITEM, false) == 0) {
            }

            ReturnMenuIntern(1);
            NextMenuInit(MENU_MODE_ITEM, &MenuMainStack_Next, &texture_blocks[3]);
            MenuMainScene->fade.FadeIn(40);
            MenuCommonInfo->now_mode = MENU_MODE_ITEM;
            break;
        case MENU_OPEN_OPTION:
            GamePad__2.KeyLock(1);
            MenuInternInit(menu_stack, MenuCommonInfo->open_type, false);

            while (ReadBGSync() != 0) {
            }

            CMenuInterPt->InitEnd();
            CMenuInterPt->ReadBGTexture(MENU_MODE_OPTION, true);

            while (CMenuInterPt->ReadBGTexture(MENU_MODE_OPTION, false) == 0) {
            }

            ReturnMenuIntern(1);
            NextMenuInit(MENU_MODE_OPTION, &MenuMainStack_Next, &texture_blocks[3]);
            break;
        case MENU_OPEN_COSTUME:
            MenuCostumeInit(menu_stack, texture_blocks, 0);
            MenuCommonInfo->now_mode = MENU_MODE_COSTUME;
            break;
        case MENU_OPEN_MAIN_CHARA_BG_DUNGEON:
        case MENU_OPEN_MAIN_CHARA_BG: {
            int town = false;

            if (MenuCommonInfo->open_type == MENU_OPEN_MAIN_CHARA_BG) {
                town = true;
            }

            MenuScreenBlackBeltSet(0);
            InitMainCharaBG(MenuArg.param[0], menu_stack, town);
            MenuCommonInfo->now_mode = MENU_MODE_MAIN_CHARA_BG;
            break;
        }
        case MENU_OPEN_GYORACE:
            MenuScreenBlackBeltSet(0);
            GyoraceMenuInit(menu_stack, texture_blocks, 0);
            sound = SYSTEM_SE_DECIDE;
            MenuCommonInfo->now_mode = MENU_MODE_GYORACE;
            break;
        case MENU_OPEN_SPHIDA:
            SphidaMenuInit(menu_stack, texture_blocks, 0);
            sound = SYSTEM_SE_DECIDE;
            MenuCommonInfo->now_mode = MENU_MODE_SPHIDA;
            break;
        case MENU_OPEN_SPHIDA_SCORE_VIEW:
            MenuScreenBlackBeltSet(0);
            SphidaScoreViewInit(menu_stack, texture_blocks, 0);
            MenuCommonInfo->now_mode = MENU_MODE_SPHIDA_SCORE_VIEW;
            break;
        case MENU_OPEN_MONSTER_BOOK:
            MonsterBookInit(menu_stack, texture_blocks, 1);
            MenuCommonInfo->now_mode = MENU_MODE_MONSTER_BOOK;
            break;
    }

    MenuSePlay(sound);
    return MenuCommonInfo->open_type;
}

int MenuExitCore() {
    dc2::menu::ResetSaveMenuManager();
    dc2::menu::ResetInventoryRepairManager();
    InitBuildUpInfoEffect(nullptr, nullptr, 0, 0.0f);
    dc2::menu::ResetMonsterBook();
    dc2::menu::ResetNameRegistration();
    dc2::menu::ResetInventionMenu();
    dc2::menu::ResetGeoramaMenus();
    CCharacter2 *chara = {};
    int          i = {};
    int          active_chara = {};
    int          leaving = {};
    CScene      *scene = {};
    mgCCamera   *camera = {};
    float        view_matrix[4][4];
    float        pos[4];
    float        world_matrix[4][4];
    float        identity[4][4];

    mgActiveLighting(old_light_menu, 0);
    MenuDeleteTextureBlock(MenuCommonInfo->tex_block);
    PauseEnable(1);
    DisablePadReset(0);
    MenuPrimFix.Initialize(nullptr, nullptr);
    MenuPrimFix.offset_x = 0;
    MenuPrimFix.offset_y = 0;

    if (MenuSePlayUsedFlag != 0) {
        sndInitPort(SND_PORT_MENU);
    }

    sndSetPortVol(SND_PORT_ENEMY, SndPortVol_Enemy);
    active_chara = MenuUserDataManPtr->active_chr_no;
    GetBattleCharaInfo();

    if (MenuArg.end_code == MENU_END_CHARA_CHANGE) {
        active_chara = MenuArg.result[0];
        SetMenuEtcFlag(MENU_ETC_FLAG_CHARA_RELOAD);
    }

    MenuCommonInfo->user_data->SetActiveChrNo(active_chara);

    if (MenuMainScene != nullptr) {
        chara = MenuMainScene->GetCharacter(0);

        if (chara != nullptr) {
            chara->SetPosition(menu_old_chara_position);
            chara->SetRotation(menu_old_chara_rotation);
        }

        if ((MenuArg.end_code == MENU_END_CHARA_CHANGE || MenuArg.end_code == MENU_END_CHARA_CHANGE_FADE) && chara != nullptr) {
            chara->UpdatePosition();
            i = 0;

            if (chara->dynamic_anime_num != 0) {
                while (i < chara->dynamic_anime_num) {
                    chara->dynamic_anime[i].ResetPosition();
                    i++;
                }
            }

            MenuMainScene->fade.FadeOut(-1, 0.0f, 0.0f, 0.0f);
        }

        MenuMainScene->SetVolBGM(MenuBGMVolume_Save);
        CT_LOG_DEBUG(Menu, "menu exit: loop={}, end_code={}, character={}, root_live={}, fade_alpha={}, frame={}",
                     GetMenuLoopType() == MENU_LOOP_DUNGEON ? "dungeon" : "town", MenuArg.end_code, active_chara,
                     chara != nullptr && chara->GetFrame() != nullptr, MenuMainScene->fade.alpha, mgPortFrameCount());
    }

    leaving = (MenuArg.end_code == MENU_END_DNG_MOVE) | (MenuArg.end_code == MENU_END_WORLD_MOVE);

    if (active_chara == 0) {
        if (MenuUserParam.chara[0]->equip[CHARA_EQUIP_MELEE].IsFishingRod() != 0) {
            if (!leaving) {
                MenuArg.end_code = MENU_END_FISHING;
                MenuArg.result[0] = MenuUserDataManPtr->GetFishingRodNo();
                MenuArg.result[1] = MenuUserDataManPtr->GetFishBait();

                if (GetMenuLoopType() == MENU_LOOP_DUNGEON) {
                    chara = MenuMainScene->GetCharacter(1);

                    if (chara != nullptr) {
                        chara->DeleteImage();
                        (static_cast<CActionChara *>(chara))->Initialize(nullptr);
                    }

                    SetupUnitMan(MenuMainScene, MenuUserDataManPtr, active_chara, nullptr);
                }
            } else {
                ReEquipFishingGameWeapon();
            }
        }
    }

    MenuPrevEndCode = -1;
    SetMenuKeyCtrlEnv(1);
    MenuPosData->ClearPos();
    // The draw environment lives in the menu arena, which is cleared below.
    const float old_projection = MenuDrawEnv->old_projection;
    MenuMainStack.stClearUsed();
    MenuPosData = nullptr;
    MenuMainStack.stSetLocked(false);
    SetDngTreeFlag(0);
    SetMenuFrameRate(2);
    CMenuInterPt = nullptr;
    menu_debug_flag = 0;
    EdEventMenuExit();
    mgSetProjection(old_projection);
    scene = GetMainScene();
    camera = scene->GetCamera(scene->active_camera);

    if (camera != nullptr) {
        camera->GetCameraMatrix(view_matrix);
        camera->GetPos(pos);
        sceVu0UnitMatrix(identity);
        sceVu0MulMatrix(world_matrix, identity, view_matrix);
        mgSetViewMatrix(world_matrix, pos);
    }

    return true;
}
} // namespace

namespace {
void MenuWorldTransformCore() {
    mgCCamera *camera = {};
    float      view_matrix[4][4];
    float      pos[4];
    float      world_matrix[4][4];
    float      identity[4][4];

    mgSetProjection(MenuDrawEnv->projection);
    camera = &MenuDrawEnv->camera;
    MenuDrawEnv->camera.GetCameraMatrix(view_matrix);
    camera->GetPos(pos);
    camera->SetSpeed(MenuDrawEnv->speed, -1.0f);
    camera->SetNextRef(MenuDrawEnv->ref);
    camera->SetNextPos(MenuDrawEnv->pos);
    camera->Step(1);
    sceVu0UnitMatrix(identity);
    sceVu0MulMatrix(world_matrix, identity, view_matrix);
    mgSetViewMatrix(world_matrix, pos);
}
} // namespace

namespace {
constexpr int kMenuWorkspaceQuadwords = 260000; /**< Capacity of the native menu's reusable work arena. */

/**
 * Physical common texture paths retained while workspace bytes are reused.
 */
std::vector<std::string> common_texture_paths;

/**
 * Owns menu workspace independently of the small serialized directory marker.
 */
std::vector<u_long128> &MenuWorkspace() {
    static std::vector<u_long128> workspace(kMenuWorkspaceQuadwords);
    return workspace;
}

/**
 * Retains physical common texture paths from the menu's logical PACK members.
 */
void RetainCommonTextures(const void *pack) {
    common_texture_paths.clear();
    for (const auto *name : {"edmenu.json", "allitem.json", "spectre.json"}) {
        if (const auto *texture = AssetDirectoryRead(pack, name, nullptr)) {
            if (const auto path = DataReadBufferPath(texture)) {
                common_texture_paths.push_back(*path);
            }
        }
    }
}

/**
 * Enters common texture documents from their retained physical paths.
 */
void EnterCommonTextures(int block) {
    for (const auto &path : common_texture_paths) {
        MgTextureEnterDocument(&mgTexManager, path, block, nullptr, nullptr);
    }
}
} // namespace

void MenuCommonBaseDataEnter(mgCMemory *pallet_memory, u_int *pack, int /*unused*/, int block) {
    RetainCommonTextures(pack);
    auto &workspace = MenuWorkspace();
    DataReadRegisterBuffer(workspace.data(), 0);
    TextureSourceForget(workspace.data());
    MenuMainTextureReadBuf.stSetBuffer(workspace.data(), static_cast<int>(workspace.size()));
    EnterCommonTextures(block);
    MenuPosData->AttachCommonTexInfo();
    MenuItemIconTextureBlock = block;
    MenuPosData->MallocPallet(pallet_memory);
    MenuPosData->SearchTransPalletNo();
    MenuPosData->ResetTextureInfoAll();
}

void MenuBaseTextureReEnter() {
    if (DataReadBufferSize(MenuMainTextureReadBuf.stack) != 0) {
        if (const auto directory = AssetDirectoryPath(MenuMainTextureReadBuf.stack)) {
            RetainCommonTextures(MenuMainTextureReadBuf.stack);
        }
    }
    const int block = MenuCommonInfo->tex_block[1];
    mgTexManager.DeleteBlock(block);
    MenuMainImageDataEnter(block);
    EnterCommonTextures(block);
    MenuPosData->AttachCommonTexInfo();
    MenuPosData->ResetTextureInfoAll();
}

int MenuMainInit(MENU_INIT_ARG *arg) {
    menuworld::MenuOpening(arg);
    return MenuInitCore(arg);
}

int MenuMainExit() {
    menuworld::MenuClosed();
    return MenuExitCore();
}

void MenuWorldTrans() {
    if (!menuworld::ViewMenuCharacter()) {
        MenuWorldTransformCore();
    }
}
