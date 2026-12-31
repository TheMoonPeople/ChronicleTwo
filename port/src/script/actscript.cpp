#include "common.h"
#include "mw_runtime.h"

#include <libvu0.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "actionchara.hpp"
#include "actscript.hpp"
#include "cameracontrol.hpp"
#include "character.hpp"
#include "colprim.hpp"
#include "dataread.hpp"
#include "dng_effect.hpp"
#include "dng_hud.hpp"
#include "dng_main.hpp"
#include "dng_object.hpp"
#include "effscript.hpp"
#include "event_func.hpp"
#include "gamepad.hpp"
#include "log/game_output.hpp"
#include "mainloop.hpp"
#include "maintex.hpp"
#include "map.hpp"
#include "mapparts.hpp"
#include "menucommon.hpp"
#include "mg_frame.hpp"
#include "mg_math.hpp"
#include "mg_memory.hpp"
#include "mg_texture.hpp"
#include "mglib.hpp"
#include "mods/host.hpp"
#include "monster.hpp"
#include "object.hpp"
#include "object/dun/companion.hpp"
#include "padcontrol.hpp"
#include "runscript.hpp"
#include "runscript_opcodes.hpp"
#include "scenesnd.hpp"
#include "snd_mngr.hpp"
#include "sound.hpp"
#include "text/bounded.hpp"
#include "userdata.hpp"
/**
 *
 * Damage entry that _SET_DMG2 entered last.
 *
 */
static ACTION_DAMAGE *LastCInfo2;
/**
 *
 * Dispatch slots used by action-script external calls.
 *
 */
static dc2::script::RunFunction ext_func[ACTION_EXT_FUNC_MAX];

CScene     *nowScene__2;
ACTION_INFO action_info;

/**
 *
 * Names of cannon objects selected by the action script.
 *
 */
struct CanonObjectNames {
    char *name[4][2]; /**< Names grouped by cannon variant. */
};

/**
 *
 * RGB colours used by the action script's rings.
 *
 */
struct RingColors {
    int rgb[4][3]; /**< Red, green and blue components of each ring colour. */
};

static int _INIT_SCRIPT(dc2::script::RunArguments stack, int argc);
static int _PROG_SET(dc2::script::RunArguments stack, int argc);
static int _PROG_GET(dc2::script::RunArguments stack, int argc);
static int _GET_ATTK_TYPE(dc2::script::RunArguments stack, int argc);
static int _GET_MOVE_TYPE(dc2::script::RunArguments stack, int argc);
static int _SET_MOVE_SPEED(dc2::script::RunArguments stack, int argc);
static int _SET_PALLET(dc2::script::RunArguments stack, int argc);
static int _CHECK_EQUIP(dc2::script::RunArguments stack, int argc);
static int _CAMERA_QUAKE(dc2::script::RunArguments stack, int argc);
static int _CHECK_PAUSE(dc2::script::RunArguments stack, int argc);
static int _GET_STATUS_ATTR(dc2::script::RunArguments stack, int argc);
static int _SE_PLAY(dc2::script::RunArguments stack, int argc);
static int _SE_LOOP_PLAY(dc2::script::RunArguments stack, int argc);
static int _GET_SHOT_TYPE(dc2::script::RunArguments stack, int argc);
static int _GET_MONS_ID(dc2::script::RunArguments stack, int argc);
static int _GET_FRONT_VEC(dc2::script::RunArguments stack, int argc);
static int _GET_PADON(dc2::script::RunArguments stack, int argc);
static int _GET_PADDOWN(dc2::script::RunArguments stack, int argc);
static int _GET_PADUP(dc2::script::RunArguments stack, int argc);
static int _GET_BTN(dc2::script::RunArguments stack, int argc);
static int _GET_PAD_HISTORY(dc2::script::RunArguments stack, int argc);
static int _RESET_PAD_HISTORY(dc2::script::RunArguments stack, int argc);
static int _GET_ACUMU_PAD(dc2::script::RunArguments stack, int argc);
static int _RESET_ACUMU_PAD(dc2::script::RunArguments stack, int argc);
static int _RUN_MAIN_MOVE(dc2::script::RunArguments stack, int argc);
static int _RUN_SHROW_MOVE(dc2::script::RunArguments stack, int argc);
static int _RUN_TAME_MOVE(dc2::script::RunArguments stack, int argc);
static int _RUN_HOLD_MOVE(dc2::script::RunArguments stack, int argc);
static int _SET_MENU_FLAG(dc2::script::RunArguments stack, int argc);
static int _GET_POS(dc2::script::RunArguments stack, int argc);
static int _GET_ROT(dc2::script::RunArguments stack, int argc);
static int _CHECK_FRONT_KEY(dc2::script::RunArguments stack, int argc);
static int _CHECK_BACK_KEY(dc2::script::RunArguments stack, int argc);
static int _SET_BLOW_ANGLE(dc2::script::RunArguments stack, int argc);
static int _SET_BLOW_MOVE(dc2::script::RunArguments stack, int argc);
static int _BLOW_START(dc2::script::RunArguments stack, int argc);
static int _RUN_ROBO_MOVE(dc2::script::RunArguments stack, int argc);
static int _SET_DMG2(dc2::script::RunArguments stack, int argc);
static int _SET_OBJ(dc2::script::RunArguments stack, int argc);
static int _SET_BODY(dc2::script::RunArguments stack, int argc);
static int _SW_EFFECT(dc2::script::RunArguments stack, int argc);
static int _SET_SND(dc2::script::RunArguments stack, int argc);
static int _SET_ACCUME_FX(dc2::script::RunArguments stack, int argc);
static int _SET_ACCUME_FLAG(dc2::script::RunArguments stack, int argc);
static int _GET_MONSTER_NOWSTS(dc2::script::RunArguments stack, int argc);
static int _SET_MURDEROUS(dc2::script::RunArguments stack, int argc);
static int _GET_TRG_DISTANCE(dc2::script::RunArguments stack, int argc);
static int _SET_TRG_ANGLE(dc2::script::RunArguments stack, int argc);
static int _SET_GUARD_FLAG(dc2::script::RunArguments stack, int argc);
static int _SET_MUTEKI(dc2::script::RunArguments stack, int argc);
static int _CHECK_HAND_OBJ(dc2::script::RunArguments stack, int argc);
static int _SET_ITEM_USED(dc2::script::RunArguments stack, int argc);
static int _THROW_HAND_OBJECT(dc2::script::RunArguments stack, int argc);
static int _CHECK_CATCH(dc2::script::RunArguments stack, int argc);
static int _RELEASE_OBJ(dc2::script::RunArguments stack, int argc);
static int _SET_SHOT(dc2::script::RunArguments stack, int argc);
static int _SET_SPECIAL_SHOT(dc2::script::RunArguments stack, int argc);
static int _SHOT(dc2::script::RunArguments stack, int argc);
static int _GET_OBJECT_POS(dc2::script::RunArguments stack, int argc);
static int _SET_DIR_GUN(dc2::script::RunArguments stack, int argc);
static int _GET_NOW_HP_RATE(dc2::script::RunArguments stack, int argc);
static int _SET_BOMB(dc2::script::RunArguments stack, int argc);
static int _GET_ACTION_CODE(dc2::script::RunArguments stack, int argc);
static int _GET_ATTK_POINT(dc2::script::RunArguments stack, int argc);
static int _GET_RING_COLOR(dc2::script::RunArguments stack, int argc);
static int _SET_MOS(dc2::script::RunArguments stack, int argc);
static int _CHECK_MOS_END(dc2::script::RunArguments stack, int argc);
static int _NOW_MOS_WAIT(dc2::script::RunArguments stack, int argc);
static int _GET_MOS_STATUS(dc2::script::RunArguments stack, int argc);
static int _SET_XCHG_STEP(dc2::script::RunArguments stack, int argc);
static int _SET_MOS_STEP(dc2::script::RunArguments stack, int argc);
static int _TRG_ON_MOS(dc2::script::RunArguments stack, int argc);
static int _RESET_MOS(dc2::script::RunArguments stack, int argc);
static int _SET_DEFAULT_MOS(dc2::script::RunArguments stack, int argc);
static int _SET_NEBA2(dc2::script::RunArguments stack, int argc);
static int _NOW_MOS_CHGWAIT(dc2::script::RunArguments stack, int argc);
static int _ESM_CREATE(dc2::script::RunArguments stack, int argc);
static int _ESM_SET_VECT1(dc2::script::RunArguments stack, int argc);
static int _ESM_SET_VECT2(dc2::script::RunArguments stack, int argc);
static int _ESM_FINISH(dc2::script::RunArguments stack, int argc);
static int _ESM_DELETE(dc2::script::RunArguments stack, int argc);
static int _ESM_SET_VALUE(dc2::script::RunArguments stack, int argc);

/**
 *
 * Associates action-script external function numbers with their handlers.
 *
 */
static RS_EXTFUNC_INFO ext_func_info[] = {
    {dc2::script::AdaptRunArguments<_INIT_SCRIPT>,        ACTION_EXT_INIT_SCRIPT       },
    {dc2::script::AdaptRunArguments<_PROG_SET>,           ACTION_EXT_PROG_SET          },
    {dc2::script::AdaptRunArguments<_PROG_GET>,           ACTION_EXT_PROG_GET          },
    {dc2::script::AdaptRunArguments<_GET_ATTK_TYPE>,      ACTION_EXT_GET_ATTK_TYPE     },
    {dc2::script::AdaptRunArguments<_GET_MOVE_TYPE>,      ACTION_EXT_GET_MOVE_TYPE     },
    {dc2::script::AdaptRunArguments<_SET_MOVE_SPEED>,     ACTION_EXT_SET_MOVE_SPEED    },
    {dc2::script::AdaptRunArguments<_SET_PALLET>,         ACTION_EXT_SET_PALLET        },
    {dc2::script::AdaptRunArguments<_CHECK_EQUIP>,        ACTION_EXT_CHECK_EQUIP       },
    {dc2::script::AdaptRunArguments<_CAMERA_QUAKE>,       ACTION_EXT_CAMERA_QUAKE      },
    {dc2::script::AdaptRunArguments<_CHECK_PAUSE>,        ACTION_EXT_CHECK_PAUSE       },
    {dc2::script::AdaptRunArguments<_GET_STATUS_ATTR>,    ACTION_EXT_GET_STATUS_ATTR   },
    {dc2::script::AdaptRunArguments<_SE_PLAY>,            ACTION_EXT_SE_PLAY           },
    {dc2::script::AdaptRunArguments<_SE_LOOP_PLAY>,       ACTION_EXT_SE_LOOP_PLAY      },
    {dc2::script::AdaptRunArguments<_GET_SHOT_TYPE>,      ACTION_EXT_GET_SHOT_TYPE     },
    {dc2::script::AdaptRunArguments<_GET_MONS_ID>,        ACTION_EXT_GET_MONS_ID       },
    {dc2::script::AdaptRunArguments<_GET_FRONT_VEC>,      ACTION_EXT_GET_FRONT_VEC     },
    {dc2::script::AdaptRunArguments<_GET_PADON>,          ACTION_EXT_GET_PADON         },
    {dc2::script::AdaptRunArguments<_GET_PADDOWN>,        ACTION_EXT_GET_PADDOWN       },
    {dc2::script::AdaptRunArguments<_GET_PADUP>,          ACTION_EXT_GET_PADUP         },
    {dc2::script::AdaptRunArguments<_GET_BTN>,            ACTION_EXT_GET_BTN           },
    {dc2::script::AdaptRunArguments<_GET_PAD_HISTORY>,    ACTION_EXT_GET_PAD_HISTORY   },
    {dc2::script::AdaptRunArguments<_RESET_PAD_HISTORY>,  ACTION_EXT_RESET_PAD_HISTORY },
    {dc2::script::AdaptRunArguments<_GET_ACUMU_PAD>,      ACTION_EXT_GET_ACUMU_PAD     },
    {dc2::script::AdaptRunArguments<_RESET_ACUMU_PAD>,    ACTION_EXT_RESET_ACUMU_PAD   },
    {dc2::script::AdaptRunArguments<_RUN_MAIN_MOVE>,      ACTION_EXT_RUN_MAIN_MOVE     },
    {dc2::script::AdaptRunArguments<_RUN_SHROW_MOVE>,     ACTION_EXT_RUN_SHROW_MOVE    },
    {dc2::script::AdaptRunArguments<_RUN_TAME_MOVE>,      ACTION_EXT_RUN_TAME_MOVE     },
    {dc2::script::AdaptRunArguments<_RUN_HOLD_MOVE>,      ACTION_EXT_RUN_HOLD_MOVE     },
    {dc2::script::AdaptRunArguments<_SET_MENU_FLAG>,      ACTION_EXT_SET_MENU_FLAG     },
    {dc2::script::AdaptRunArguments<_GET_POS>,            ACTION_EXT_GET_POS           },
    {dc2::script::AdaptRunArguments<_GET_ROT>,            ACTION_EXT_GET_ROT           },
    {dc2::script::AdaptRunArguments<_CHECK_FRONT_KEY>,    ACTION_EXT_CHECK_FRONT_KEY   },
    {dc2::script::AdaptRunArguments<_CHECK_BACK_KEY>,     ACTION_EXT_CHECK_BACK_KEY    },
    {dc2::script::AdaptRunArguments<_SET_BLOW_ANGLE>,     ACTION_EXT_SET_BLOW_ANGLE    },
    {dc2::script::AdaptRunArguments<_SET_BLOW_MOVE>,      ACTION_EXT_SET_BLOW_MOVE     },
    {dc2::script::AdaptRunArguments<_BLOW_START>,         ACTION_EXT_BLOW_START        },
    {dc2::script::AdaptRunArguments<_RUN_ROBO_MOVE>,      ACTION_EXT_RUN_ROBO_MOVE     },
    {dc2::script::AdaptRunArguments<_SET_DMG2>,           ACTION_EXT_SET_DMG2          },
    {dc2::script::AdaptRunArguments<_SET_OBJ>,            ACTION_EXT_SET_OBJ           },
    {dc2::script::AdaptRunArguments<_SET_BODY>,           ACTION_EXT_SET_BODY          },
    {dc2::script::AdaptRunArguments<_SW_EFFECT>,          ACTION_EXT_SW_EFFECT         },
    {dc2::script::AdaptRunArguments<_SET_SND>,            ACTION_EXT_SET_SND           },
    {dc2::script::AdaptRunArguments<_SET_ACCUME_FX>,      ACTION_EXT_SET_ACCUME_FX     },
    {dc2::script::AdaptRunArguments<_SET_ACCUME_FLAG>,    ACTION_EXT_SET_ACCUME_FLAG   },
    {dc2::script::AdaptRunArguments<_GET_MONSTER_NOWSTS>, ACTION_EXT_GET_MONSTER_NOWSTS},
    {dc2::script::AdaptRunArguments<_SET_MURDEROUS>,      ACTION_EXT_SET_MURDEROUS     },
    {dc2::script::AdaptRunArguments<_GET_TRG_DISTANCE>,   ACTION_EXT_GET_TRG_DISTANCE  },
    {dc2::script::AdaptRunArguments<_SET_TRG_ANGLE>,      ACTION_EXT_SET_TRG_ANGLE     },
    {dc2::script::AdaptRunArguments<_SET_GUARD_FLAG>,     ACTION_EXT_SET_GUARD_FLAG    },
    {dc2::script::AdaptRunArguments<_SET_MUTEKI>,         ACTION_EXT_SET_MUTEKI        },
    {dc2::script::AdaptRunArguments<_CHECK_HAND_OBJ>,     ACTION_EXT_CHECK_HAND_OBJ    },
    {dc2::script::AdaptRunArguments<_SET_ITEM_USED>,      ACTION_EXT_SET_ITEM_USED     },
    {dc2::script::AdaptRunArguments<_THROW_HAND_OBJECT>,  ACTION_EXT_THROW_HAND_OBJECT },
    {dc2::script::AdaptRunArguments<_CHECK_CATCH>,        ACTION_EXT_CHECK_CATCH       },
    {dc2::script::AdaptRunArguments<_RELEASE_OBJ>,        ACTION_EXT_RELEASE_OBJ       },
    {dc2::script::AdaptRunArguments<_SET_SHOT>,           ACTION_EXT_SET_SHOT          },
    {dc2::script::AdaptRunArguments<_SET_SPECIAL_SHOT>,   ACTION_EXT_SET_SPECIAL_SHOT  },
    {dc2::script::AdaptRunArguments<_SHOT>,               ACTION_EXT_SHOT              },
    {dc2::script::AdaptRunArguments<_GET_OBJECT_POS>,     ACTION_EXT_GET_OBJECT_POS    },
    {dc2::script::AdaptRunArguments<_SET_DIR_GUN>,        ACTION_EXT_SET_DIR_GUN       },
    {dc2::script::AdaptRunArguments<_GET_NOW_HP_RATE>,    ACTION_EXT_GET_NOW_HP_RATE   },
    {dc2::script::AdaptRunArguments<_SET_BOMB>,           ACTION_EXT_SET_BOMB          },
    {dc2::script::AdaptRunArguments<_GET_ACTION_CODE>,    ACTION_EXT_GET_ACTION_CODE   },
    {dc2::script::AdaptRunArguments<_GET_ATTK_POINT>,     ACTION_EXT_GET_ATTK_POINT    },
    {dc2::script::AdaptRunArguments<_GET_RING_COLOR>,     ACTION_EXT_GET_RING_COLOR    },
    {dc2::script::AdaptRunArguments<_SET_MOS>,            ACTION_EXT_SET_MOS           },
    {dc2::script::AdaptRunArguments<_CHECK_MOS_END>,      ACTION_EXT_CHECK_MOS_END     },
    {dc2::script::AdaptRunArguments<_NOW_MOS_WAIT>,       ACTION_EXT_NOW_MOS_WAIT      },
    {dc2::script::AdaptRunArguments<_GET_MOS_STATUS>,     ACTION_EXT_GET_MOS_STATUS    },
    {dc2::script::AdaptRunArguments<_SET_XCHG_STEP>,      ACTION_EXT_SET_XCHG_STEP     },
    {dc2::script::AdaptRunArguments<_SET_MOS_STEP>,       ACTION_EXT_SET_MOS_STEP      },
    {dc2::script::AdaptRunArguments<_TRG_ON_MOS>,         ACTION_EXT_TRG_ON_MOS        },
    {dc2::script::AdaptRunArguments<_RESET_MOS>,          ACTION_EXT_RESET_MOS         },
    {dc2::script::AdaptRunArguments<_SET_DEFAULT_MOS>,    ACTION_EXT_SET_DEFAULT_MOS   },
    {dc2::script::AdaptRunArguments<_SET_NEBA2>,          ACTION_EXT_SET_NEBA2         },
    {dc2::script::AdaptRunArguments<_NOW_MOS_CHGWAIT>,    ACTION_EXT_NOW_MOS_CHGWAIT   },
    {dc2::script::AdaptRunArguments<_ESM_CREATE>,         ACTION_EXT_ESM_CREATE        },
    {dc2::script::AdaptRunArguments<_ESM_SET_VECT1>,      ACTION_EXT_ESM_SET_VECT1     },
    {dc2::script::AdaptRunArguments<_ESM_SET_VECT2>,      ACTION_EXT_ESM_SET_VECT2     },
    {dc2::script::AdaptRunArguments<_ESM_FINISH>,         ACTION_EXT_ESM_FINISH        },
    {dc2::script::AdaptRunArguments<_ESM_DELETE>,         ACTION_EXT_ESM_DELETE        },
    {dc2::script::AdaptRunArguments<_ESM_SET_VALUE>,      ACTION_EXT_ESM_SET_VALUE     },
    {nullptr,                                             ACTION_EXT_END               }
};

void ParabolicInitialVector(float *result, float *from, float *to, float gravity, float flight_time);

/**
 *
 * Reads an action script value as an integer, converting a float slot when needed.
 *
 */
static int GetStackInt(dc2::script::RunArguments slot) {
    return dc2::script::RunInteger(slot);
}

/**
 *
 * Reads an action script value as a float, converting an integer slot when needed.
 *
 */
static float GetStackFloat(dc2::script::RunArguments slot) {
    return dc2::script::RunFloat(slot);
}

/**
 *
 * Returns the string pointer stored in an action script slot.
 *
 */
static char *GetStackString(dc2::script::RunArguments slot) {
    return dc2::script::RunCString(slot);
}

/**
 *
 * Writes an integer through an action script reference slot.
 *
 */
static void SetStack(dc2::script::RunArguments slot, int value) {
    dc2::script::RunOutput(slot).val.i = value;
}

/**
 *
 * Writes a float through an action script reference slot.
 *
 */
static void SetStack(dc2::script::RunArguments slot, float value) {
    dc2::script::RunOutput(slot).val.f = value;
}

/**
 *
 * Resolves every action output before a callback updates any result.
 *
 */
static void ValidateActionOutputs(dc2::script::RunArguments args) {
    for (std::size_t index = 0; index < args.Remaining(); ++index) {
        const auto slot = args + index;
        if (slot.At().type == RS_PTR) {
            dc2::script::RunOutput(slot);
        }
    }
}

/**
 *
 * Resets the current action character script.
 *
 */
int _INIT_SCRIPT(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->ResetScript();
    return true;
}

/**
 *
 * Sets the current action character program number from the script.
 *
 */
int _PROG_SET(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    action_info.chara->prog = GetStackInt(stack);
    return true;
}

/**
 *
 * Returns the current action character program number to the script.
 *
 */
int _PROG_GET(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    SetStack(stack, action_info.chara->prog);
    return true;
}

/**
 *
 * Returns the current action character attack type to the script.
 *
 */
int _GET_ATTK_TYPE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    SetStack(stack, action_info.chara->attack_type);
    return true;
}

/**
 *
 * Returns the current action character movement type to the script.
 *
 */
int _GET_MOVE_TYPE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    SetStack(stack, action_info.chara->move_type);
    return true;
}

/**
 *
 * Sets the action character movement speed, using the default for nonpositive input.
 *
 */
int _SET_MOVE_SPEED(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    float speed = GetStackFloat(stack);

    if (speed <= 0.0f) {
        speed = 3.0f;
    }

    action_info.chara->accele.move_speed = speed;
    return true;
}

/**
 *
 * Starts a palette color animation on the action character.
 *
 */
int _SET_PALLET(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc < 5 || argc > 6) {
        return false;
    }

    int red = GetStackInt(stack++);
    int green = GetStackInt(stack++);
    int blue = GetStackInt(stack++);
    int pulses = GetStackInt(stack++);
    int duration = GetStackInt(stack++);
    int repeats = 0;

    if (argc == 6) {
        repeats = GetStackInt(stack);
    }

    action_info.chara->pallet[0].SetAnim(red, green, blue, pulses, duration, repeats);
    return true;
}

/**
 *
 * Returns the equipped item number for the selected equipment slot.
 *
 */
int _CHECK_EQUIP(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2 || DngUserData == nullptr || action_info.chara == nullptr) {
        return false;
    }

    const int   slot = GetStackInt(stack++);
    CHARA_DATA *character = DngUserData->GetCharaDataPtr(action_info.chara->chara_type);
    if (character == nullptr || slot < 0 || static_cast<std::size_t>(slot) >= std::size(character->equip)) {
        return false;
    }
    SetStack(stack, character->equip[slot].item_no);
    return true;
}

/**
 *
 * Starts a dungeon camera quake with the requested strength and duration.
 *
 */
static int _CAMERA_QUAKE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (nowScene__2 == nullptr && action_info.chara->hold_type == ACTION_HOLD_ENEMY) {
        return false;
    }
    DNG_BATTLE_AREA *area = &nowScene__2->battle_area;

    if (area == nullptr) {
        return false;
    }

    float power = GetStackFloat(stack++);
    int   duration = GetStackInt(stack);
    area->quake_power = power;
    area->quake_step = area->quake_power / (float) duration;
    area->quake_count = duration;
    return true;
}

/**
 *
 * Reports whether a requested dungeon battle pause flag is set.
 *
 */
static int _CHECK_PAUSE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (nowScene__2 == nullptr && action_info.chara->hold_type == ACTION_HOLD_ENEMY) {
        return false;
    }
    DNG_BATTLE_AREA *pause = {};

    if (argc != 2) {
        return false;
    }

    pause = &nowScene__2->battle_area;

    if (pause == nullptr) {
        return false;
    }

    int mask = GetStackInt(stack++);
    SetStack(stack, static_cast<int>(pause->pause_flag & mask));
    return true;
}

/**
 *
 * Returns the battle character status attributes.
 *
 */
int _GET_STATUS_ATTR(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    int attributes = GetBattleCharaInfo()->GetAttr();
    SetStack(stack, attributes);
    return true;
}

/**
 *
 * Plays a sound effect from the action character sound bank.
 *
 */
int _SE_PLAY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2) {
        return false;
    }

    int requested_bank = GetStackInt(stack++);
    int sound = GetStackInt(stack);
    int bank = -1;

    if (requested_bank == -1) {
        bank = action_info.chara->sound_info.se_bank;
    }

    if (bank == -1) {
        return false;
    }

    sndSePlay(bank, sound, 0);
    return true;
}

/**
 *
 * Starts or stops a looped sound effect for the action character.
 *
 */
int _SE_LOOP_PLAY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 3) {
        return false;
    }

    int requested_bank = GetStackInt(stack++);
    int sound = GetStackInt(stack++);
    int loop = GetStackInt(stack);
    int bank = -1;

    if (requested_bank == -1) {
        bank = action_info.chara->sound_info.se_bank;
    }

    if (bank == -1) {
        return false;
    }

    CLoopSeMngr *sounds = action_info.chara->sound_info.loop_se;

    if (sounds != nullptr) {
        sounds->SeLoopPlayStop(bank, sound, loop, 13);
    }

    return true;
}

/**
 *
 * Returns the attack type of the battle character ranged weapon.
 *
 */
int _GET_SHOT_TYPE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    int attack_type = GetBattleCharaInfo()->equip[CHARA_EQUIP_SUB].GetAttackType();
    SetStack(stack, attack_type);
    return true;
}

/**
 *
 * Returns the active monster form identifier, or minus one for another character.
 *
 */
int _GET_MONS_ID(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    int monster_id = -1;

    if (DngUserData->GetActiveChrNo() == USER_CHARA_MONSTER) {
        monster_id = GetBattleCharaInfo()->GetMonsterID();
    }

    SetStack(stack, monster_id);
    return true;
}

/**
 *
 * Writes the action character facing direction to script outputs.
 *
 */
int _GET_FRONT_VEC(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    sceVu0FVECTOR front;

    if (argc != 3) {
        return false;
    }

    sceVu0CopyVector(front, action_info.chara->front_vec);
    SetStack(stack++, front[0]);
    SetStack(stack++, front[1]);
    SetStack(stack, front[2]);
    return true;
}

/**
 *
 * Returns the current gamepad buttons held down.
 *
 */
static int _GET_PADON(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (argc <= 0) {
        return false;
    }

    SetStack(stack, GamePad__2.GetPadOn());
    return true;
}

/**
 *
 * Returns gamepad buttons pressed this frame.
 *
 */
static int _GET_PADDOWN(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (argc <= 0) {
        return false;
    }

    SetStack(stack, GamePad__2.GetPadDown());
    return true;
}

/**
 *
 * Returns gamepad buttons released this frame.
 *
 */
static int _GET_PADUP(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (argc <= 0) {
        return false;
    }

    SetStack(stack, GamePad__2.GetPadUp());
    return true;
}

/**
 *
 * Returns the state of a selected logical gamepad button.
 *
 */
int _GET_BTN(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (argc <= 0) {
        return false;
    }

    int button = GetStackInt(stack++);
    SetStack(stack, PadCtrl.Btn(button));
    return true;
}

/**
 *
 * Returns the action character recorded gamepad history.
 *
 */
int _GET_PAD_HISTORY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc <= 0) {
        return false;
    }

    SetStack(stack, static_cast<int>(action_info.chara->pad_history));
    return true;
}

/**
 *
 * Clears the action character recorded gamepad history.
 *
 */
int _RESET_PAD_HISTORY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->pad_history = 0;
    return true;
}

/**
 *
 * Returns the number of steps for which the charge button has been held.
 *
 */
int _GET_ACUMU_PAD(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    SetStack(stack, action_info.chara->acumu_pad);
    return true;
}

/**
 *
 * Clears the count of steps for which the charge button has been held.
 *
 */
int _RESET_ACUMU_PAD(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->acumu_pad = 0;
    return true;
}

/**
 *
 * Runs human or monster movement according to the character movement type.
 *
 */
int _RUN_MAIN_MOVE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    int move_type = {};

    move_type = action_info.chara->move_type;

    switch (move_type) {
        case ACTION_MOVE_HUMAN:
            action_info.chara->HumanMoveIF();
            break;
        case ACTION_MOVE_MONSTER:
            action_info.chara->MonsterMoveIF();
            break;
    }

    return true;
}

/**
 *
 * Moves the character on foot while it holds something to throw.
 *
 */
int _RUN_SHROW_MOVE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->HumanShrowMoveIF();
    return true;
}

/**
 *
 * Moves the character on foot while it charges an attack.
 *
 */
int _RUN_TAME_MOVE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->HumanTameMoveIF();
    return true;
}

/**
 *
 * Moves the character on foot while it aims a gun, with the given standing and moving motions.
 *
 */
int _RUN_HOLD_MOVE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2) {
        return false;
    }

    char *stand_motion = GetStackString(stack++);
    action_info.chara->HumanGunMoveIF(stand_motion, GetStackString(stack));
    return true;
}

/**
 *
 * Runs the robot movement handler selected by its movement type.
 *
 */
int _RUN_ROBO_MOVE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    int input = GetStackInt(stack);

    switch (action_info.chara->move_type) {
        case ACTION_MOVE_ROBO_WALK:
        case ACTION_MOVE_ROBO_WALK2:
            action_info.chara->RoboWalkMoveIF(input);
            break;
        case ACTION_MOVE_ROBO_TANK:
        case ACTION_MOVE_ROBO_TANK2:
            action_info.chara->RoboTankMoveIF(input);
            break;
        case ACTION_MOVE_ROBO_BIKE:
            action_info.chara->RoboBikeMoveIF(input);
            break;
        case ACTION_MOVE_ROBO_AIR:
        case ACTION_MOVE_ROBO_AIR2:
            action_info.chara->RoboAirMoveIF(1, input);
            break;
    }

    return true;
}

/**
 *
 * Sets whether the character may open the menu.
 *
 */
int _SET_MENU_FLAG(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    action_info.chara->menu_flag = GetStackInt(stack);
    return true;
}

/**
 *
 * Writes the action character world position to three script outputs.
 *
 */
static int _GET_POS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float pos[4];

    if (argc != 3) {
        return false;
    }

    action_info.chara->GetPosition(pos);
    SetStack(stack++, pos[0]);
    SetStack(stack++, pos[1]);
    SetStack(stack, pos[2]);
    return true;
}

/**
 *
 * Writes the action character rotation to three script outputs.
 *
 */
static int _GET_ROT(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float rot[4];

    if (argc != 3) {
        return false;
    }

    action_info.chara->GetRotation(rot);
    SetStack(stack++, rot[0]);
    SetStack(stack++, rot[1]);
    SetStack(stack, rot[2]);
    return true;
}

/**
 *
 * Returns how closely the camera-relative stick input aligns with the character facing direction.
 *
 */
int _CHECK_FRONT_KEY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float facing[4];
    float stick[4];
    float stick_x = {};
    float stick_y = {};
    float camera_angle = {};

    if (argc != 1) {
        return false;
    }

    camera_angle = action_info.camera->GetAngle();
    sceVu0CopyVector(facing, action_info.chara->front_vec);
    stick_x = GamePad__2.GetLXf();
    stick_y = GamePad__2.GetLYf();
    stick[0] = stick_x * cosf(camera_angle) + stick_y * sinf(camera_angle);
    stick[2] = -stick_x * sinf(camera_angle) + stick_y * cosf(camera_angle);
    stick[3] = 1.0f;
    stick[1] = 0.0f;
    sceVu0Normalize(stick, stick);
    sceVu0Normalize(facing, facing);
    SetStack(stack, sceVu0InnerProduct(facing, stick));
    return true;
}

/**
 *
 * Reports whether stick input points behind a locked-on character.
 *
 */
int _CHECK_BACK_KEY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float rot[4];

    if (argc != 1) {
        return false;
    }

    if (action_info.chara->lock_on == 0) {
        SetStack(stack, 0);
        return true;
    }

    action_info.chara->GetRotation(rot);
    float camera_angle = action_info.camera->GetAngle();
    float stick_x = GamePad__2.GetLXf();
    float stick_y = GamePad__2.GetLYf();
    float x = stick_x * cosf(camera_angle) + stick_y * sinf(camera_angle);
    float z = -stick_x * sinf(camera_angle) + stick_y * cosf(camera_angle);
    float back = rot[1] - PI;

    if (back < -PI) {
        back += TWO_PI;
    }

    if (x != 0.0f && z != 0.0f && mgAngleCmp(back, atan2f(x, z), 1.2566371f) == 0) {
        SetStack(stack, 1);
        return true;
    }

    SetStack(stack, 0);
    return true;
}

/**
 *
 * Turns the action character opposite its knockback vector.
 *
 */
int _SET_BLOW_ANGLE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 0) {
        return false;
    }

    CActionChara *chara = action_info.chara;
    float         angle = atan2f(-chara->blow_vec[0], -chara->blow_vec[2]);
    action_info.chara->SetRotation(0.0f, angle, 0.0f);
    return true;
}

/**
 *
 * Sets a timed movement impulse in the character-relative direction.
 *
 */
int _SET_BLOW_MOVE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float rot[4];

    if (argc > 4) {
        return false;
    }

    action_info.chara->add_speed = GetStackFloat(stack++);
    action_info.chara->add_decel = GetStackFloat(stack++);
    action_info.chara->add_time = GetStackInt(stack++);
    float yaw = 0.0f;

    if (argc == 4) {
        yaw = DEG_TO_RAD * GetStackFloat(stack);
    }

    action_info.chara->GetRotation(rot);
    yaw += rot[1];

    if (yaw > PI) {
        yaw -= TWO_PI;
    }

    if (yaw < -PI) {
        yaw += TWO_PI;
    }

    float dir[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    float matrix[4][4];
    sceVu0UnitMatrix(matrix);
    sceVu0RotMatrixY(matrix, matrix, yaw);
    sceVu0ApplyMatrix(dir, matrix, dir);
    sceVu0CopyVector(action_info.chara->add_vec, dir);
    return true;
}

/**
 *
 * Starts a timed knockback with speed, deceleration and duration from the script.
 *
 */
static int _BLOW_START(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 3) {
        return false;
    }

    action_info.chara->blow_speed = GetStackFloat(stack++);
    action_info.chara->blow_speed =
        action_info.chara->blow_speed * action_info.chara->blow_rate;
    action_info.chara->blow_decel = GetStackFloat(stack++);
    action_info.chara->blow_time = GetStackInt(stack);
    return true;
}

/**
 *
 * Enters damage dealt between two named frames while a motion plays, and sets its power rate.
 *
 */
static int _SET_DMG2(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc < 8 || argc > 9) {
        return false;
    }

    char      *frame_name_a = GetStackString(stack++);
    char      *frame_name_b = GetStackString(stack++);
    const auto hit_argument = stack++;
    char      *hit_name = GetStackString(hit_argument);
    float      radius = 2.0f * GetStackFloat(stack++);
    float      power_rate = GetStackFloat(stack++);
    char      *motion = GetStackString(stack++);
    float      start_ratio = GetStackFloat(stack++);
    float      end_ratio = GetStackFloat(stack++);

    if (argc == 9) {
        GetStackString(stack);
    }

    const auto             owned_hit = dc2::script::RunRetainedText(hit_argument);
    dc2::script::OwnedText owned_chara;
    if (argc == 9) {
        owned_chara = dc2::script::RunRetainedText(stack);
    }
    LastCInfo2 = action_info.chara->EntryDamage2(
        frame_name_a, frame_name_b, owned_hit, radius, motion, start_ratio, end_ratio, owned_chara);

    if (LastCInfo2 == nullptr) {
        dc2::log::PrintGame("CACT:DMG_ENTRY_ERR %s\n", hit_name);
        return false;
    }

    LastCInfo2->power_rate = power_rate;
    return true;
}

/**
 *
 * Registers a named frame as an action object slot.
 *
 */
static int _SET_OBJ(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2) {
        return false;
    }

    int   number = GetStackInt(stack++);
    char *name = GetStackString(stack);

    if (action_info.chara->EntryObject(name, number) == nullptr) {
        dc2::log::PrintGame("not found %s\n", name);
        return false;
    }

    return true;
}

/**
 *
 * Enters a body collision sphere around one of the character's entered objects.
 *
 */
static int _SET_BODY(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2) {
        return false;
    }

    int number = GetStackInt(stack++);
    return action_info.chara->EntryBodyCol(number, 2.0f * GetStackFloat(stack)) != nullptr;
}

/**
 *
 * Schedules a sword effect between named frames during a motion.
 *
 */
static int _SW_EFFECT(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc < 9 || argc > 10) {
        return false;
    }

    const auto        arguments = stack;
    ACTION_SW_EFFECT *effect = action_info.chara->GetSwEffectPtr();

    if (effect == nullptr) {
        return false;
    }

    int sword_no = GetStackInt(stack++);

    if (sword_no < 0 || sword_no > CHARA_SWORD_EFFECT_MAX - 1) {
        return false;
    }

    if (action_info.chara->sword_effect[sword_no] == nullptr) {
        return false;
    }

    GetStackString(stack++);
    float start = GetStackFloat(stack++);
    float end = GetStackFloat(stack++);
    GetStackString(stack++);
    GetStackString(stack++);
    int length = GetStackInt(stack++);
    int hold_time = GetStackInt(stack++);
    int fade_time = GetStackInt(stack++);

    if (argc == 10) {
        GetStackString(stack);
    }

    const auto             owned_motion = dc2::script::RunRetainedText(arguments + 1);
    const auto             owned_start = dc2::script::RunRetainedText(arguments + 4);
    const auto             owned_end = dc2::script::RunRetainedText(arguments + 5);
    dc2::script::OwnedText owned_chara;
    if (argc == 10) {
        owned_chara = dc2::script::RunRetainedText(arguments + 9);
    }
    effect->sword_no = sword_no;
    effect->motion = owned_motion;
    effect->chara = owned_chara;
    effect->start = start;
    effect->end = end;
    effect->frame0 = owned_start;
    effect->frame1 = owned_end;
    effect->length = length;
    effect->hold_time = hold_time;
    effect->fade_time = fade_time;
    effect->wait = 0;
    action_info.chara->sw_effect_num = static_cast<s8>(std::max(std::clamp(static_cast<int>(action_info.chara->sw_effect_num), 0, static_cast<int>(ACTION_SW_EFFECT_MAX)),
                                                                static_cast<int>(effect - action_info.chara->sw_effect) + 1));
    return true;
}

/**
 *
 * Schedules a sound effect between frames of a named motion.
 *
 */
int _SET_SND(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    int   se_no = GetStackInt(stack++);
    char *motion = GetStackString(stack++);
    float start_ratio = GetStackFloat(stack++);
    float end_ratio = GetStackFloat(stack++);
    char *chara_name = nullptr;

    if (argc > 4) {
        chara_name = GetStackString(stack);
    }

    for (int i = 0; i < ACTION_SOUND_MAX; i++) {
        if (action_info.chara->sound[i].se_no == -1) {
            const float            first = action_info.chara->GetWaitToFrame(motion, start_ratio, chara_name);
            const float            last = action_info.chara->GetWaitToFrame(motion, end_ratio, chara_name);
            dc2::script::OwnedText owned_chara;
            if (argc > 4) {
                owned_chara = dc2::script::RunRetainedText(stack);
            }
            action_info.chara->sound[i].se_no = se_no;
            action_info.chara->sound[i].start_frame = first;
            action_info.chara->sound[i].end_frame = last;
            action_info.chara->sound[i].chara = owned_chara;
            action_info.chara->sound[i].unk_c = 0;
            return true;
        }
    }

    return false;
}

/**
 *
 * Associates an action object frame and effect number with the charge effect.
 *
 */
int _SET_ACCUME_FX(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2 || action_info.chara == nullptr) {
        return false;
    }

    if (action_info.chara->accume_effect == nullptr) {
        return false;
    }

    int object_no = GetStackInt(stack++);
    int effect_no = GetStackInt(stack);
    if (object_no < 0 || static_cast<std::size_t>(object_no) >= std::size(action_info.chara->object)) {
        return false;
    }
    mgCFrame *frame = action_info.chara->object[object_no].frame;

    if (frame == nullptr) {
        return false;
    }

    action_info.chara->accume.frame = frame;
    action_info.chara->accume.effect_no = effect_no;
    action_info.chara->accume.active = false;
    return true;
}

/**
 *
 * Changes the action character charge effect mode and input accumulation state.
 *
 */
int _SET_ACCUME_FLAG(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    if (action_info.chara->accume_effect == nullptr) {
        return false;
    }

    int mode = GetStackInt(stack);

    switch (mode) {
        case ACCUME_EFFECT_MODE_START: {
            int            i = {};
            ACCUME_EFFECT *effect = action_info.chara->accume_effect;
            effect->frame = action_info.chara->accume.frame;
            effect->mode = ACCUME_EFFECT_MODE_START;
            effect->unk_314 = 0;
            effect->unk_318 = 0;
            effect->unk_320 = 0;
            effect->unk_324 = 0;
            effect->scale = 3.0f;

            for (i = 0; i < 32; i++) {
                effect->clear[i] = 0;
            }

            if (effect->frame == nullptr) {
                dc2::log::PrintGame("err1\n");
            }

            action_info.chara->accume.active = true;
            break;
        }
        case ACCUME_EFFECT_MODE_OFF:
            action_info.chara->accume_effect->mode = mode;
            action_info.chara->acumu_pad = 0;
            action_info.chara->accume.active = false;
            break;
        default:
            action_info.chara->accume_effect->mode = mode;

            if (mode == ACCUME_EFFECT_MODE_END || mode == ACCUME_EFFECT_MODE_END_ALT) {
                action_info.chara->accume.active = false;
            }

            break;
    }

    return true;
}

/**
 *
 * Returns the current status of the targeted monster.
 *
 */
int _GET_MONSTER_NOWSTS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (nowScene__2 == nullptr && action_info.chara->hold_type == ACTION_HOLD_ENEMY) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    int status = 0;
    int monster_no = action_info.chara->target_no;

    if (monster_no != -1) {
        CActionChara *monster = static_cast<CActionChara *>(nowScene__2->GetCharacter(monster_no));

        if (monster != nullptr) {
            status = monster->now_status;
        }
    }

    SetStack(stack, status);
    return true;
}

/**
 *
 * Sets the action character aggression value and its duration.
 *
 */
int _SET_MURDEROUS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 2) {
        return false;
    }

    action_info.chara->murderous = GetStackInt(stack++);
    action_info.chara->murderous_time = GetStackInt(stack);
    return true;
}

/**
 *
 * Returns the distance from the action character to its target.
 *
 */
int _GET_TRG_DISTANCE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    SetStack(stack, action_info.chara->GetTargetDist(nowScene__2));
    return true;
}

/**
 *
 * Turns the action character toward a nearby target at a limited rate.
 *
 */
int _SET_TRG_ANGLE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (nowScene__2 == nullptr && action_info.chara->hold_type == ACTION_HOLD_ENEMY) {
        return false;
    }
    float target_position[4];
    float position[4];
    float rotation_divisor = {};
    float radius = {};

    if (argc != 2) {
        return false;
    }

    radius = GetStackFloat(stack++);
    rotation_divisor = GetStackFloat(stack);
    int target_no = action_info.chara->target_no;

    if (target_no == -1) {
        return true;
    }

    CActiveMonster *target = static_cast<CActiveMonster *>(nowScene__2->GetCharacter(target_no));

    if (target != nullptr) {
        if (target->target_dist < (radius + radius) + target->GetBodyWidth()) {
            target->GetEntryObjectPos(CHARA_ENTRY_GROUP_TARGET, 0, target_position);
            action_info.chara->GetPosition(position);
            target_position[0] -= position[0];
            target_position[1] = 0.0f;
            target_position[2] -= position[2];
            mgCFrame *frame = action_info.chara->CObjectFrame::frame;
            float     angle = atan2f(target_position[0], target_position[2]);
            float     rotation = unitRotation(frame, angle, rotation_divisor);
            action_info.chara->SetRotation(0.0f, rotation, 0.0f);
        }
    }

    return true;
}

/**
 *
 * Sets the action character guard flag.
 *
 */
int _SET_GUARD_FLAG(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    action_info.chara->guard_flag = GetStackInt(stack);
    return true;
}

/**
 *
 * Sets the action character invulnerability duration.
 *
 */
static int _SET_MUTEKI(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    action_info.chara->muteki_time = GetStackInt(stack);
    return true;
}

/**
 *
 * Returns the type of object held by the action character.
 *
 */
int _CHECK_HAND_OBJ(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    SetStack(stack, action_info.chara->hold_type);
    return true;
}

/**
 *
 * Runs the held item action and returns its result.
 *
 */
int _SET_ITEM_USED(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    SetStack(stack, action_info.chara->UsedItemAction());
    return true;
}

/**
 *
 * Throws the item object held by the action character.
 *
 */
int _THROW_HAND_OBJECT(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->ThrowItemObject();
    return true;
}

/**
 *
 * Catches a monster or picks up a stone at the named frame, or with three arguments kicks or looks for a stone to kick.
 *
 */
int _CHECK_CATCH(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    char *name = GetStackString(stack++);

    if (argc == 1) {
        action_info.chara->CheckEnemyCatch(name);
    }

    if (argc == 3) {
        int kick = GetStackInt(stack++);
        int found = action_info.chara->CheckKeri(name, kick);
        SetStack(stack, found);
    }

    return true;
}

/**
 *
 * Releases or throws held characters and clears the held object state.
 *
 */
int _RELEASE_OBJ(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (nowScene__2 == nullptr && action_info.chara->hold_type == ACTION_HOLD_ENEMY) {
        return false;
    }
    float held_pos[4];
    float start_pos[4];
    float direction[4];
    float target_pos[4];
    int   throw_it = 0;

    if (argc == 1) {
        throw_it = GetStackInt(stack);
    }

    DNG_BATTLE_AREA *area = {};

    if (nowScene__2 != nullptr && (area = &nowScene__2->battle_area) != nullptr &&
        !(area->pause_flag & DNG_PAUSE_WEAPON_DRAW)) {
        action_info.chara->Show(1, 1);
    }

    if (action_info.chara->hold_type == ACTION_HOLD_ITEM && throw_it == 0) {
        action_info.chara->RemoveThrowItem();
    }

    int chara_no = DNG_CHARA_SLOT_MONSTER;

    if (action_info.chara->hold_type == ACTION_HOLD_ENEMY) {
        do {
            CActionChara *held = static_cast<CActionChara *>(nowScene__2->GetCharacter(chara_no));

            if (held != nullptr && held->catch_state == ACTION_CATCH_HELD) {
                held->catch_frame->GetWorldPosition0(held_pos);
                held->CObjectFrame::frame->DeleteReference();
                held->SetPosition(held_pos);

                if (throw_it == 0) {
                    held->catch_frame = nullptr;
                    held->catch_state = ACTION_CATCH_NONE;
                    held->no_hit_time = 5;
                    static_cast<CActiveMonster *>(held)->req_prog = MONSTER_PROG_LAND;
                } else {

                    (action_info.chara)->GetPosition(start_pos);
                    sceVu0CopyVector(direction, action_info.chara->front_vec);
                    direction[3] = 1.0f;
                    float distance = 100.0f;

                    if (action_info.chara->lock_on != 0) {
                        CActionChara *target = static_cast<CActionChara *>(nowScene__2->GetCharacter(
                            action_info.chara->target_no));

                        if (target != nullptr) {
                            target->GetEntryObjectPos(CHARA_ENTRY_GROUP_TARGET, 0, target_pos);
                            start_pos[3] = 1.0f;
                            target_pos[3] = 1.0f;
                            distance = mgDistVector(start_pos, target_pos);

                            if (!(distance <= 120.0f)) {
                                distance = 120.0f;
                            }
                        }
                    }

                    sceVu0Normalize(direction, direction);
                    sceVu0ScaleVectorXYZ(direction, direction, distance);
                    sceVu0AddVector(direction, direction, start_pos);

                    ParabolicInitialVector(held->blow_vec, start_pos, direction, 0.6f, 10.0f);
                    held->catch_frame = nullptr;
                    held->catch_state = ACTION_CATCH_THROWN;
                    held->no_hit_time = 5;
                    held->damage_req = ACTION_DAMAGE_REQ_THROWN;
                    float offset[4] = {0.0f, 0.0f, 0.0f, 1.0f};
                    sceVu0CopyVector(held->velocity, offset);
                    action_info.chara->release_timing = ACTION_RELEASE_THROW_ENEMY;
                }
            }

            chara_no++;
        } while (chara_no < DNG_CHARA_SLOT_MONSTER_END);
    }

    if (action_info.chara->hold_type == ACTION_HOLD_STONE) {
        action_info.chara->hold_parts = nullptr;
        action_info.chara->hold_frame = nullptr;
        action_info.chara->release_timing = ACTION_RELEASE_THROW_STONE;
    }

    action_info.chara->hold_type = ACTION_HOLD_NONE;
    return true;
}

/**
 *
 * Creates Monica ranged magic effect and its damage collision primitive.
 *
 */
void ShotMonicaMagic(float *position, float *direction, float scale) {
    char *effect_name = {};
    char *unused_name = {};
    int   effect_power = {};
    GetBattleCharaInfo()->equip[CHARA_EQUIP_SUB].GetEffectReadType(&effect_name, &unused_name, &effect_power);
    action_info.chara->effect_man->CreateEffSpt(effect_name, dc2::dungeon::acting_slot, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    action_info.chara->effect_man->SetScriptVect2(direction, 0, -1);
    float tint = (float) effect_power / 255.0f;
    tint *= 1.5f;
    action_info.chara->effect_man->SetValue(0, tint, -1, -1);
    action_info.chara->effect_man->SetScriptTargetId(action_info.chara->target_no, -1, -1);
    CColPrim *prim = ColPrimMan.GetPrim();

    if (prim != nullptr) {
        prim->SetDamage("\x83\x82\x83j\x83J\x96\x82\x96@", 0);
        prim->range = 500.0f;
        SetDamageParam(prim, 1);
        prim->damage = fptosi((float) prim->damage * scale);
        action_info.chara->effect_man->SetColPrim(prim, -1, -1);
        calcWeaponParam2(5, prim->param->hit_count);
    }

    sndSePlay(action_info.chara->sound_info.se_bank, 13, 0);
}

/**
 *
 * Creates a normal gun shot effect and its damage collision primitive.
 *
 */
void ShotNormalGun(float *position, float *direction) {
    action_info.chara->effect_man->CreateEffSpt("\x8F"
                                                "e\x92"
                                                "e",
                                                0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    sceVu0ScaleVector(direction, direction, 20.0f);
    action_info.chara->effect_man->SetScriptVect2(direction, 0, -1);
    CColPrim *prim = ColPrimMan.GetPrim();

    if (prim != nullptr) {
        prim->SetDamage("\x83\x86\x83\x8A\x83X\x8F"
                        "e\x8DU\x8C\x82",
                        0);
        prim->range = 300.0f;
        SetDamageParam(prim, 1);
        action_info.chara->effect_man->SetColPrim(prim, -1, -1);
        calcWeaponParam2(1, prim->param->hit_count);
    }

    action_info.chara->effect_man->CreateEffSpt("\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                                "b\x83V\x83\x85",
                                                0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    sndSePlay(action_info.chara->sound_info.se_bank, 5, 0);
}

/**
 *
 * Creates a machine gun shot and stores its collision primitive for the active burst.
 *
 */
void ShotMachineGun(float *position, float *direction, char *damage_name, float damage) {
    MachineGun.Set(position, direction);
    CColPrim *prim = ColPrimMan.GetPrim();
    int       col_prim_id = -1;

    if (prim != nullptr) {
        prim->SetDamage(damage_name, 0);
        prim->SetCoord(position, position, 5.0f);
        prim->range = damage;
        SetDamageParam(prim, 1);
        col_prim_id = prim->id;
        calcWeaponParam2(1, prim->param->hit_count);
    }

    MachineGun.col_prim_id[MachineGun.index] = col_prim_id;
    action_info.chara->effect_man->CreateEffSpt("\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                                "b\x83V\x83\x85",
                                                0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    CActionChara *owner = action_info.chara;

    if (owner->sound_info.loop_se != nullptr) {
        owner->sound_info.loop_se->SeLoopPlayStop(owner->sound_info.se_bank, 5, 5, 13);
    }
}

/**
 *
 * Creates a grenade projectile with a linked damage collision primitive.
 *
 */
void ShotGrenadGun(float *position, float *direction) {
    float muzzle[4];
    sceVu0ScaleVector(muzzle, direction, 500.0f);
    sceVu0AddVector(muzzle, position, muzzle);
    direction[1] += 0.1f;
    CRocketLauncher *launcher = RocketLauncher.Get();

    if (launcher != nullptr) {
        launcher->SetPos(position, muzzle, direction);
        launcher->target_chara = action_info.chara->target_no;
        launcher->speed = 20.0f;
        launcher->homing_delay = 4;
        launcher->homing_time = 30;
        CColPrim *prim = ColPrimMan.GetPrim();
        int       col_prim_id = -1;

        if (prim != nullptr) {
            prim->SetDamage("\x83O\x83\x8C\x83l\x81[\x83hG", 0);
            prim->SetCoord(position, 5.0f);
            prim->range = 500.0f;
            SetDamageParam(prim, 1);
            col_prim_id = prim->id;
            calcWeaponParam2(1, prim->param->hit_count);
        }

        launcher->col_prim_id = col_prim_id;
    }

    action_info.chara->effect_man->CreateEffSpt("\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                                "b\x83V\x83\x85",
                                                0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    sndSePlay(action_info.chara->sound_info.se_bank, 5, 0);
}

/**
 *
 * Creates a colored laser projectile with a linked damage collision primitive.
 *
 */
void ShotLaserGun(float *position, float *direction, int type) {
    float muzzle[4];
    float target[4];
    sceVu0ScaleVector(muzzle, direction, 20.0f);
    sceVu0AddVector(muzzle, position, muzzle);
    sceVu0ScaleVector(target, direction, 500.0f);
    sceVu0AddVector(target, muzzle, target);
    CLaserGun *laser = LaserGun.Get();

    if (laser != nullptr) {
        laser->SetPos(muzzle, target, direction);
        laser->target_chara = action_info.chara->target_no;
        laser->speed = 30.0f;
        laser->homing_delay = 99999;
        laser->homing_time = 0;
        laser->SetVisualCode(type);
        CColPrim *prim = ColPrimMan.GetPrim();
        int       col_prim_id = -1;

        if (prim != nullptr) {
            prim->SetDamage("\x83\x8C\x81[\x83U\x81[G", 0);
            prim->SetCoord(muzzle, 5.0f);
            prim->range = 500.0f;
            SetDamageParam(prim, 1);
            col_prim_id = prim->id;
            calcWeaponParam2(1, prim->param->hit_count);
        }

        laser->col_prim_id = col_prim_id;
    }

    action_info.chara->effect_man->CreateEffSpt("\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                                "b\x83V\x83\x85",
                                                0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    action_info.chara->effect_man->SetValue(0, 1, 0, -1);
    float color_d{};
    float color_b{};
    float color_c{};
    float color_a{};

    if (type == 0) {
        color_a = 64.0f;
        color_b = 128.0f;
        color_c = color_a;
        color_d = color_b;
    }

    if (type == 1) {
        color_a = 64.0f;
        color_c = 128.0f;
        color_b = color_a;
        color_d = color_c;
    }

    if (type == 2) {
        color_a = 128.0f;
        color_b = 32.0f;
        color_d = 180.0f;
        color_c = color_a;
    }

    action_info.chara->effect_man->SetValue(1, color_a, 0, -1);
    action_info.chara->effect_man->SetValue(2, color_b, 0, -1);
    action_info.chara->effect_man->SetValue(3, color_c, 0, -1);
    action_info.chara->effect_man->SetValue(4, color_d, 0, -1);
    sndSePlay(action_info.chara->sound_info.se_bank, 5, 0);
}

/**
 *
 * Fires Max's gun or Monica's magic from one of the character's entered objects.
 *
 */
int _SET_SHOT(dc2::script::RunArguments stack, int argc) {
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float             position[4];
    float             direction[4];
    int               whp[2];
    int               magic_whp[2];
    int               object_no = {};
    int               wait = {};
    float             scale = {};
    CBattleCharaInfo *info = {};
    mgCFrame         *muzzle = {};
    mgCFrame         *grip = {};
    CGameDataUsed    *equip = {};
    int               attack_type = {};
    int               laser_type = {};

    if (argc < 4 || argc > 5) {
        return false;
    }

    object_no = GetStackInt(stack++);
    GetStackString(stack++);
    GetStackInt(stack++);
    wait = GetStackInt(stack++);
    if (action_info.chara == nullptr || object_no < 0 ||
        static_cast<std::size_t>(object_no) >= std::size(action_info.chara->object)) {
        return false;
    }
    scale = 1.0f;

    if (argc == 5) {
        scale = GetStackFloat(stack);
    }

    info = GetBattleCharaInfo();
    if (info == nullptr) {
        return false;
    }
    int chr_no = info->chr_no;

    const std::array told = {static_cast<float>(chr_no), static_cast<float>(object_no), scale};

    sceVu0CopyVector(direction, action_info.chara->front_vec);
    sceVu0CopyVector(position, action_info.chara->object[object_no].pos);

    if (chr_no == USER_CHARA_MAX) {
        info->GetNowWhp(1, whp);
        muzzle = action_info.chara->SearchObject("sp");
        grip = action_info.chara->SearchObject("gcol00");

        if (muzzle != nullptr && grip != nullptr) {
            muzzle->GetWorldPosition0(direction);
            grip->GetWorldPosition0(position);
            sceVu0SubVector(direction, direction, position);
            sceVu0Normalize(direction, direction);
        }

        equip = info->equip;
        attack_type = equip[CHARA_EQUIP_SUB].GetAttackType();

        if (whp[0] > 0) {
            if (attack_type == WEAPON_ATTACK_GUN || attack_type == WEAPON_ATTACK_GUN_2) {
                if (action_info.chara->shot_wait > 0) {
                    return true;
                }

                action_info.chara->shot_wait = wait;
            }

            if (dc2::mods::Fire(dc2::mods::Hook::HeroShoot, told)) {
                return true;
            }

            if (attack_type == WEAPON_ATTACK_GUN || attack_type == WEAPON_ATTACK_GUN_2) {
                ShotNormalGun(position, direction);
            }

            if (attack_type == WEAPON_ATTACK_MACHINE_GUN) {
                ShotMachineGun(position, direction, "\x82x\x83}\x83V\x83\x93\x83K\x83\x93", 300.0f);
            }

            if (attack_type == WEAPON_ATTACK_LAUNCHER) {
                ShotGrenadGun(position, direction);
            }

            if (attack_type == WEAPON_ATTACK_LASER) {
                laser_type = LASER_VISUAL_GREEN;

                if (equip[CHARA_EQUIP_SUB].item_no == 0x1F) {
                    laser_type = LASER_VISUAL_GREEN;
                }

                if (equip[CHARA_EQUIP_SUB].item_no == 0x20) {
                    laser_type = LASER_VISUAL_BLUE;
                }

                if (equip[CHARA_EQUIP_SUB].item_no == 0x22) {
                    laser_type = LASER_VISUAL_PURPLE;
                }

                ShotLaserGun(position, direction, laser_type);
            }
        } else {
            sndSePlay(action_info.chara->sound_info.se_bank, 4, 0);
        }
    }

    if (chr_no == USER_CHARA_MONICA) {
        if (action_info.chara->shot_wait > 0) {
            return true;
        }

        action_info.chara->shot_wait = wait;
        info->GetNowWhp(1, magic_whp);

        if (magic_whp[0] > 0 && !dc2::mods::Fire(dc2::mods::Hook::HeroShoot, told)) {
            ShotMonicaMagic(position, direction, scale);
        }
    }

    return true;
}

/**
 *
 * Fires a charged magic sword projectile from a named action object.
 *
 */
int _SET_SPECIAL_SHOT(dc2::script::RunArguments stack, int argc) {
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float facing[4];
    float position[4];
    float direction[4];

    if (argc != 1) {
        return false;
    }

    char             *object_name = GetStackString(stack);
    CBattleCharaInfo *info = GetBattleCharaInfo();

    if (info->GetMagicSwordCounterNow() <= 0) {
        return true;
    }

    if (action_info.chara->shot_wait > 0) {
        return true;
    }

    action_info.chara->shot_wait = 5;

    if (dc2::mods::Fire(dc2::mods::Hook::HeroShoot, std::array{static_cast<float>(info->chr_no), -1.0f, 1.0f})) {
        info->ClearMagicSwordPow();
        return true;
    }

    mgCFrame *object = action_info.chara->SearchObject(object_name);

    if (object == nullptr) {
        return false;
    }

    sceVu0CopyVector(facing, action_info.chara->front_vec);
    object->GetWorldPosition0(position);
    sceVu0CopyVector(direction, action_info.chara->front_vec);
    char *effects[4] = {"\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x89\xCE", "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x95X", "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x97\x8B", "\x83\x82\x83j\x83J\x96\x82\x96@\x81|\x95\x97"};
    action_info.chara->effect_man->CreateEffSpt(effects[info->GetMagicSwordElem()], dc2::dungeon::acting_slot, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    action_info.chara->effect_man->SetScriptVect2(direction, 0, -1);
    action_info.chara->effect_man->SetValue(0, 0.0f, -1, -1);
    action_info.chara->effect_man->SetScriptTargetId(action_info.chara->target_no, -1, -1);
    CColPrim *prim = ColPrimMan.GetPrim();

    if (prim != nullptr) {
        prim->SetDamage("\x83\x82\x83j\x83J\x96\x82\x96@", 0);
        prim->damage = info->GetMagicSwordPow();
        prim->element[info->GetMagicSwordElem()] = 100;
        prim->element[info->GetMagicSwordElem()] = 100;
        action_info.chara->effect_man->SetColPrim(prim, -1, -1);
    }

    info->ClearMagicSwordPow();
    return true;
}

/**
 *
 * Fires the ridepod's weapon from its muzzle frames.
 *
 */
int _SHOT(dc2::script::RunArguments stack, int argc) {
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float position[4];
    float target_pos[4];
    float direction[4];

    CBattleCharaInfo *info = GetBattleCharaInfo();
    int               left = GetStackInt(stack);

    if (action_info.chara->shot_wait > 0) {
        return true;
    }

    action_info.chara->shot_wait = 2;

    if (dc2::mods::Fire(dc2::mods::Hook::HeroShoot, std::array{static_cast<float>(info->chr_no), static_cast<float>(left), 1.0f})) {
        return true;
    }

    int        attack_type = info->equip[0].GetAttackType();
    static int sw = 1;
    static int canon_slot = 0;
    mgCFrame  *muzzle = {};
    mgCFrame  *barrel = {};

    if (attack_type != WEAPON_ATTACK_RIDEPOD_LASER) {
        if (attack_type == WEAPON_ATTACK_BEAM) {
            if (left != 0) {
                muzzle = action_info.chara->SearchObject("dcol01");
            } else {
                muzzle = action_info.chara->SearchObject("dcol00");
            }
        } else if (sw != 0) {
            muzzle = action_info.chara->SearchObject("dcol00");
            sw = 0;
        } else {
            muzzle = action_info.chara->SearchObject("dcol01");
            sw = 1;
        }

        if (muzzle == nullptr) {
            return false;
        }

        muzzle->GetWorldPosition0(position);
    } else {
        CanonObjectNames canon = {
            {{"dcol_rf00", "dcol_rf01"},
             {"dcol_lf00", "dcol_lf01"},
             {"dcol_rb00", "dcol_rb01"},
             {"dcol_lb00", "dcol_lb01"}}
        };
        muzzle = action_info.chara->SearchObject(canon.name[canon_slot][0]);
        barrel = action_info.chara->SearchObject(canon.name[canon_slot][1]);
        canon_slot++;

        if (canon_slot >= 4) {
            canon_slot = 0;
        }

        if (muzzle == nullptr || barrel == nullptr) {
            return false;
        }

        muzzle->GetWorldPosition0(position);
        barrel->GetWorldPosition0(target_pos);
    }

    float rocket_target[4];
    float missile_target[4];
    float laser_target[4];
    float beam_target[4];
    int   whp[2];
    float beam_offset[4];
    sceVu0CopyVector(direction, action_info.chara->front_vec);
    info->GetNowWhp(1, whp);

    if (whp[0] > 0) {
        if (attack_type == WEAPON_ATTACK_LAUNCHER) {
            sceVu0ScaleVector(rocket_target, direction, 500.0f);
            sceVu0AddVector(rocket_target, position, rocket_target);
            CRocketLauncher *launcher = RocketLauncher.Get();

            if (launcher != nullptr) {
                launcher->SetPos(position, rocket_target, direction);
                launcher->target_chara = action_info.chara->target_no;
                launcher->speed = 20.0f;
                launcher->homing_delay = 2;
                launcher->homing_time = 30;
                CColPrim *prim = ColPrimMan.GetPrim();
                int       col_prim_id = -1;

                if (prim != nullptr) {
                    prim->SetDamage("\x83\x8D\x83{\x83L\x83\x83\x83m\x83\x93", 0);
                    prim->SetCoord(position, 10.0f);
                    SetDamageParam(prim, 1);
                    col_prim_id = prim->id;
                    calcWeaponParam2(1, prim->param->hit_count);
                    sndSePlay(action_info.chara->sound_info.se_bank, 7, 0);
                }

                launcher->col_prim_id = col_prim_id;
            }
        }

        if (attack_type == WEAPON_ATTACK_MACHINE_GUN) {
            ShotMachineGun(position, direction, "\x83\x8D\x83{\x83}\x83V\x83\x93\x83K\x83\x93", 500.0f);
            static int cnt = 0;
            cnt++;

            if (cnt > 2) {
                cnt = 0;
                CLoopSeMngr *sounds = action_info.chara->sound_info.loop_se;

                if (sounds != nullptr) {
                    sounds->SeLoopPlayStop(action_info.chara->sound_info.se_bank, 6, 10, 13);
                }
            }
        }

        if (attack_type == WEAPON_ATTACK_MISSILE) {
            sceVu0ScaleVector(missile_target, direction, 500.0f);
            sceVu0AddVector(missile_target, position, missile_target);
            direction[0] += direction[2] * (fRand(1.0f) - 0.5f);
            direction[2] += direction[0] * (fRand(1.0f) - 0.5f);
            direction[1] += fRand(1.0f);
            CRocketLauncher *launcher = RocketLauncher.Get();

            if (launcher != nullptr) {
                launcher->SetPos(position, missile_target, direction);
                launcher->target_chara = action_info.chara->target_no;
                CColPrim *prim = ColPrimMan.GetPrim();
                int       col_prim_id = -1;

                if (prim != nullptr) {
                    prim->SetDamage("\x83\x8D\x83{\x83\x89\x83\x93\x83`\x83\x83", 0);
                    prim->SetCoord(position, 5.0f);
                    SetDamageParam(prim, 1);
                    col_prim_id = prim->id;
                    calcWeaponParam2(1, prim->param->hit_count);
                    sndSePlay(action_info.chara->sound_info.se_bank, 7, 0);
                }

                launcher->col_prim_id = col_prim_id;
            }
        }

        if (attack_type == WEAPON_ATTACK_RIDEPOD_LASER) {
            sceVu0ScaleVector(laser_target, direction, 500.0f);
            sceVu0AddVector(laser_target, position, laser_target);
            sceVu0SubVector(direction, target_pos, position);
            sceVu0Normalize(direction, direction);
            CLaserGun *laser = LaserGun.Get();

            if (laser != nullptr) {
                laser->SetPos(position, laser_target, direction);
                laser->target_chara = action_info.chara->target_no;
                laser->SetVisualCode(LASER_VISUAL_CYAN);
                CColPrim *prim = ColPrimMan.GetPrim();
                int       col_prim_id = -1;

                if (prim != nullptr) {
                    prim->SetDamage("\x83\x8D\x83{\x83\x8C\x81[\x83U\x81[", 0);
                    prim->SetCoord(position, 5.0f);
                    SetDamageParam(prim, 1);
                    col_prim_id = prim->id;
                    calcWeaponParam2(1, prim->param->hit_count);
                    sndSePlay(action_info.chara->sound_info.se_bank, 7, 0);
                }

                laser->col_prim_id = col_prim_id;
                action_info.chara->effect_man->CreateEffSpt("\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                                            "b\x83V\x83\x85",
                                                            0, 0);
                action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
                action_info.chara->effect_man->SetValue(0, 1, 0, -1);
                action_info.chara->effect_man->SetValue(1, 0.0f, 0, -1);
                action_info.chara->effect_man->SetValue(2, 128.0f, 0, -1);
                action_info.chara->effect_man->SetValue(3, 128.0f, 0, -1);
                action_info.chara->effect_man->SetValue(4, 160.0f, 0, -1);
                action_info.chara->shot_wait = 4;
            }
        }

        if (attack_type == WEAPON_ATTACK_BEAM) {
            sceVu0ScaleVector(beam_target, direction, 500.0f);
            sceVu0AddVector(beam_target, position, beam_target);
            sceVu0ScaleVector(beam_offset, direction, 20.0f);
            sceVu0AddVector(position, position, beam_offset);
            CLaserGun *laser = LaserGun.Get();

            if (laser != nullptr) {
                laser->SetPos(position, beam_target, direction);
                laser->target_chara = action_info.chara->target_no;
                laser->SetVisualCode(LASER_VISUAL_ORANGE);
                CColPrim *prim = ColPrimMan.GetPrim();
                int       col_prim_id = -1;

                if (prim != nullptr) {
                    prim->SetDamage("\x83\x8D\x83{\x83\x8C\x81[\x83U\x81[", 0);
                    prim->SetCoord(position, 5.0f);
                    SetDamageParam(prim, 1);
                    col_prim_id = prim->id;
                    calcWeaponParam2(1, prim->param->hit_count);
                }

                laser->col_prim_id = col_prim_id;
                action_info.chara->effect_man->CreateEffSpt("\x83}\x83Y\x83\x8B\x83t\x83\x89\x83"
                                                            "b\x83V\x83\x85",
                                                            0, 0);
                action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
                action_info.chara->effect_man->SetValue(0, 1, 0, -1);
                action_info.chara->effect_man->SetValue(1, 128.0f, 0, -1);
                action_info.chara->effect_man->SetValue(2, 64.0f, 0, -1);
                action_info.chara->effect_man->SetValue(3, 0.0f, 0, -1);
                action_info.chara->effect_man->SetValue(4, 160.0f, 0, -1);
                action_info.chara->shot_wait = 4;
            }
        }
    }

    return true;
}

/**
 *
 * Writes the world position of a named action object to script outputs.
 *
 */
int _GET_OBJECT_POS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float pos[4];

    if (argc != 4) {
        return false;
    }

    auto      next = stack + 1;
    mgCFrame *object = action_info.chara->SearchObject(GetStackString(stack));

    if (object == nullptr) {
        return false;
    }

    object->GetWorldPosition0(pos);
    SetStack(next++, pos[0]);
    SetStack(next++, pos[1]);
    SetStack(next, pos[2]);
    return true;
}

/**
 *
 * Enables directional gun aiming for the action character.
 *
 */
int _SET_DIR_GUN(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->dir_gun = true;
    return true;
}

/**
 *
 * Returns the current battle character HP divided by maximum HP.
 *
 */
int _GET_NOW_HP_RATE(dc2::script::RunArguments stack, int argc) {
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    ValidateActionOutputs(stack);
    if (argc != 1) {
        return false;
    }

    CBattleCharaInfo *info = GetBattleCharaInfo();
    int               now_hp = info->GetNowHp_i();
    int               maximum_hp = info->GetMaxHp_i();
    if (maximum_hp == 0) {
        return false;
    }
    int rate = now_hp / maximum_hp;
    SetStack(stack, (float) rate);
    return true;
}

/**
 *
 * Reduces the battle character HP to five percent.
 *
 */
int _SET_BOMB(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    GetBattleCharaInfo()->SetHpRate(0.05f);
    return true;
}

/**
 *
 * Returns the model number of the battle character primary equipment.
 *
 */
int _GET_ACTION_CODE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    int model_no = GetBattleCharaInfo()->GetEquipTablePtr(0)->GetModelNo();
    SetStack(stack, model_no);
    return true;
}

/**
 *
 * Returns the attack status value of a selected weapon parameter slot.
 *
 */
int _GET_ATTK_POINT(dc2::script::RunArguments stack, int argc) {
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    ValidateActionOutputs(stack);
    if (argc != 2) {
        return false;
    }

    const int         index = GetStackInt(stack++);
    CBattleCharaInfo *info = GetBattleCharaInfo();
    if (info == nullptr || index < 0 || static_cast<std::size_t>(index) >= std::size(info->weapon_param)) {
        return false;
    }
    SetStack(stack, info->weapon_param[index].status[WEAPON_STAT_ATTACK]);
    return true;
}

/**
 *
 * Returns the RGB color of the equipped ring effect.
 *
 */
int _GET_RING_COLOR(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    char *effect_name = {};
    char *unused_name = {};
    int   effect_power = {};

    if (argc != 3) {
        return false;
    }

    int ring_type = GetBattleCharaInfo()->equip[CHARA_EQUIP_SUB].GetEffectReadType(&effect_name, &unused_name, &effect_power);

    if (ring_type < 0 || ring_type > 3) {
        return false;
    }

    RingColors colors = {
        {{255, 64, 64}, {128, 255, 255}, {128, 64, 255}, {96, 255, 160}}
    };
    SetStack(stack++, colors.rgb[ring_type][0]);
    SetStack(stack++, colors.rgb[ring_type][1]);
    SetStack(stack, colors.rgb[ring_type][2]);
    return true;
}

/**
 *
 * Starts a named motion on the action character or a named linked character.
 *
 */
static int _SET_MOS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    char         *motion = nullptr;
    char         *chara_name = nullptr;
    int           flag = 0;
    float         speed = -1.0f;
    CActionChara *target = {};

    if (argc <= 0 || argc > 4) {
        return false;
    }

    if (argc > 0) {
        motion = GetStackString(stack++);
    }

    if (argc >= 2) {
        speed = GetStackFloat(stack++);
    }

    if (argc >= 3) {
        flag = GetStackInt(stack++);
    }

    if (argc == 4) {
        chara_name = GetStackString(stack);
    }

    if (motion == nullptr) {
        return false;
    }

    target = action_info.chara;

    if (chara_name != nullptr) {
        target = target->SearchChara(chara_name);

        if (target == nullptr) {
            return false;
        }
    }

    target->SetMotion(motion, flag, 1);

    if (speed > 0.0f) {
        target->SetStep(speed);
    }

    return true;
}

/**
 *
 * Reports whether the current or named motion has ended.
 *
 */
static int _CHECK_MOS_END(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float result{};

    if (argc == 1) {
        result = action_info.chara->CheckMotionEnd(nullptr);
    }

    if (argc == 2) {
        char *name = GetStackString(stack + 1);

        if (name == nullptr) {
            return false;
        }

        result = action_info.chara->CheckMotionEnd(name);
    }

    SetStack(stack, result);
    return true;
}

/**
 *
 * Returns how far through its motion the character, or the named part, is.
 *
 */
static int _NOW_MOS_WAIT(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float result{};

    if (argc == 1) {
        result = action_info.chara->GetNowFrameWait(nullptr);
    }

    if (argc == 2) {
        char *name = GetStackString(stack + 1);

        if (name == nullptr) {
            return false;
        }

        result = action_info.chara->GetNowFrameWait(name);
    }

    SetStack(stack, result);
    return true;
}

/**
 *
 * Returns the action character motion change wait.
 *
 */
int _NOW_MOS_CHGWAIT(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    SetStack(stack, action_info.chara->GetChgStepWait());
    return true;
}

/**
 *
 * Returns the status of the current or named motion.
 *
 */
static int _GET_MOS_STATUS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    int status{};

    if (argc == 1) {
        status = action_info.chara->GetMotionStatus(nullptr);
    }

    if (argc == 2) {
        char *name = GetStackString(stack + 1);

        if (name == nullptr) {
            return false;
        }

        status = action_info.chara->GetMotionStatus(name);
    }

    SetStack(stack, status);
    return true;
}

/**
 *
 * Sets the action character motion blend speed.
 *
 */
int _SET_XCHG_STEP(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (argc != 1) {
        return false;
    }

    float         blend_speed = GetStackFloat(stack);
    CActionChara *chara = action_info.chara;
    chara->blend_speed = blend_speed;

    if (blend_speed >= 1.0f) {
        chara->blend = 1.0f;
    }

    return true;
}

/**
 *
 * Sets the playback step of the action character motion.
 *
 */
int _SET_MOS_STEP(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    action_info.chara->SetStep(GetStackFloat(stack));
    return true;
}

/**
 *
 * Requests advancement of the action character motion sequence.
 *
 */
int _TRG_ON_MOS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->seq_advance = true;
    return true;
}

/**
 *
 * Resets the action character motion.
 *
 */
int _RESET_MOS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    action_info.chara->ResetMotion();
    return true;
}

/**
 *
 * Sets the default motion name for the action character.
 *
 */
int _SET_DEFAULT_MOS(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 1) {
        return false;
    }

    const auto name = dc2::script::RunText(stack);
    auto      &owned = action_info.chara->default_motion;
    if (name.size() >= owned.size() || dc2::text::Fit(name, name.size()).size() != name.size()) {
        return false;
    }
    dc2::text::Copy(owned, name);
    return true;
}

/**
 *
 * Slows the character's motion while its status condition slows it.
 *
 */
int _SET_NEBA2(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (GetBattleCharaInfo() == nullptr) {
        return false;
    }
    if (GetBattleCharaInfo()->GetAttr() & CHARA_STATUS_SLOW) {
        action_info.chara->SetStep(0.7f * action_info.chara->GetDefaultStep());
    }

    return true;
}

/**
 *
 * Creates a named effect script and optionally returns its effect slot.
 *
 */
static int _ESM_CREATE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (action_info.chara->effect_man == nullptr) {
        return false;
    }

    char *name = GetStackString(stack++);

    switch (argc) {
        case 1:
            action_info.chara->effect_man->CreateEffSpt(name, dc2::dungeon::acting_slot, 0);
            break;
        case 2: {
            int id = action_info.chara->effect_man->CreateEffSpt(name, 0, 1);

            if (id <= -1) {
                return false;
            }

            SetStack(stack, id);
            break;
        }
    }

    return true;
}

/**
 *
 * Sets the first script vector of an effect slot.
 *
 */
static int _ESM_SET_VECT1(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float vect[4];

    if (action_info.chara->effect_man == nullptr) {
        return false;
    }

    int index = GetStackInt(stack++);
    vect[0] = GetStackFloat(stack++);
    vect[1] = GetStackFloat(stack++);
    vect[2] = GetStackFloat(stack);
    vect[3] = 1.0f;

    if (index >= 0) {
        return action_info.chara->effect_man->SetScriptVect1(vect, 0, index);
    }

    return action_info.chara->effect_man->SetScriptVect1(vect, 0, -1);
}

/**
 *
 * Sets the second script vector of an effect slot.
 *
 */
static int _ESM_SET_VECT2(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    float vect[4];

    if (action_info.chara->effect_man == nullptr) {
        return false;
    }

    int index = GetStackInt(stack++);
    vect[0] = GetStackFloat(stack++);
    vect[1] = GetStackFloat(stack++);
    vect[2] = GetStackFloat(stack);
    vect[3] = 1.0f;

    if (index >= 0) {
        return action_info.chara->effect_man->SetScriptVect2(vect, 0, index);
    }

    return action_info.chara->effect_man->SetScriptVect2(vect, 0, -1);
}

/**
 *
 * Requests the finish program for an effect script slot.
 *
 */
static int _ESM_FINISH(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    CEffectScriptMan *effect_script = {};
    int               effect_id = {};

    effect_id = GetStackInt(stack);

    if (effect_id < 0) {
        return false;
    }

    effect_script = action_info.chara->effect_man;

    if (effect_script == nullptr) {
        return false;
    }

    effect_script->SetScriptProgNo(EFFECT_SCRIPT_PROG_FINISH, 0, effect_id);
    return true;
}

/**
 *
 * Deletes an effect script slot owned by the action character.
 *
 */
static int _ESM_DELETE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    CEffectScriptMan *effect_script = {};
    int               effect_id = {};

    effect_id = GetStackInt(stack);

    if (effect_id < 0) {
        return false;
    }

    effect_script = action_info.chara->effect_man;

    if (effect_script == nullptr) {
        return false;
    }

    effect_script->DeleteEffSpt(0, effect_id);
    return true;
}

/**
 *
 * Sets an integer or float value in an effect script slot.
 *
 */
static int _ESM_SET_VALUE(dc2::script::RunArguments stack, int argc) {
    ValidateActionOutputs(stack);
    if (action_info.chara == nullptr) {
        return false;
    }
    if (argc != 3) {
        return false;
    }

    int effect_id = GetStackInt(stack++);
    int value_no = GetStackInt(stack++);
    int result = {};

    switch (stack.At().type) {
        case RS_INT:
            result = action_info.chara->effect_man->SetValue(value_no, GetStackInt(stack), 0, effect_id);
            break;
        case RS_FLOAT:
            result =
                action_info.chara->effect_man->SetValue(value_no, GetStackFloat(stack), 0, effect_id);
            break;
        default:
            return false;
    }

    return result;
}

/**
 *
 * Loads an action script with allocated stack and call data and registers its external functions.
 *
 */
int SetActionScript(CRunScript *script, std::span<u8> program, mgCMemory *memory) {
    if (script == nullptr || memory == nullptr || program.empty() || memory->lock != 0) {
        return false;
    }
    constexpr int stack_quadwords = (sizeof(RS_STACKDATA) * 0x80 + 15) / 16;
    constexpr int call_quadwords = (sizeof(RS_CALLDATA) * 0x200 + 15) / 16;
    if (dc2::memory::RemainingBytes(*memory).size() <=
        static_cast<std::size_t>(stack_quadwords + call_quadwords) * sizeof(u_long128)) {
        return false;
    }
    auto *stack = dc2::memory::NewArray<RS_STACKDATA>(*memory, 0x80);
    auto *call_data = dc2::memory::NewArray<RS_CALLDATA>(*memory, 0x200);
    if (stack == nullptr || call_data == nullptr ||
        !script->load(program, std::span<RS_STACKDATA>(stack, 0x80), std::span<RS_CALLDATA>(call_data, 0x200))) {
        return false;
    }
    if (!script->BindRetainedTextArena(*memory, std::span(stack, 0x80))) {
        script->DeleteProgram();
        return false;
    }
    script->ext_func(ext_func, ACTION_EXT_FUNC_MAX);
    return true;
}

/**
 *
 * Builds the action script external function lookup table.
 *
 */
void SetActionExtendTable() {
    int i = {};
    int j = {};

    for (i = 0; i < ACTION_EXT_FUNC_MAX; i++) {
        ext_func[i] = nullptr;
    }

    for (i = 0;; i++) {
        if (ext_func_info[i].func == nullptr) {
            break;
        }

        if (0 < i) {
            j = 0;

            do {
                if (ext_func_info[i].no == ext_func_info[j].no) {
                    dc2::log::PrintGame("chr]same ext_func_no!!!\n");

                    while (1) {
                    }
                }

                j++;
            } while (j < i);
        }

        if (ext_func_info[i].no < 0 || ext_func_info[i].no >= ACTION_EXT_FUNC_MAX) {
            dc2::log::PrintGame("ext func over!!");
        } else {
            ext_func[ext_func_info[i].no] = ext_func_info[i].func;
        }
    }
}

/**
 *
 * Calculates an initial velocity between two points for a timed parabolic flight.
 *
 */
void ParabolicInitialVector(float *result, float *from, float *to, float gravity, float flight_time) {
    float fall_distance = gravity * flight_time;
    result[0] = (to[0] - from[0]) / flight_time;
    result[1] = (2.0f * (to[1] - from[1]) - flight_time * fall_distance) / (2.0f * flight_time);
    result[2] = (to[2] - from[2]) / flight_time;
    result[3] = 1.0f;
    result[1] *= -1.0f;
}
