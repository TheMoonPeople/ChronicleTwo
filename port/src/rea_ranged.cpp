// REA mod (PC port) 0.0.0.32: ranged attacks and monster aggro.
//
// Shot falloff (retail CMonsterMan::CheckDamage, ps2/src/monster.cpp): a hit from a collision primitive deals full
// damage while it is within prim->range / 2 of where it started, then the damage falls linearly to 0 at prim->range,
// and 0 ("no effect") beyond. The ranges come from these Shot* functions: Monica's magic 500, Max's normal gun 300,
// machine gun = its script value, grenade and laser guns 500. The overrides below are the retail bodies with the
// range multiplied by the Attack Range pick (ReaRoguelikeFalloffScale: x1.1 per level, no falloff at Lv 20).
//
// Aggro (retail): there is no sight-radius field; each monster's script compares GET_TARGET_DIST against its own
// constants. The override returns ReaAggroRemap(distance, game.rea_aggro_scale x Stealth).
#include "common.h"
#include "mw_runtime.h"

#include <libvu0.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
#include "monster.hpp"
#include "object.hpp"
#include "padcontrol.hpp"
#include "runscript.hpp"
#include "runscript_opcodes.hpp"
#include "scenesnd.hpp"
#include "snd_mngr.hpp"

#include "monster.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "runscript.hpp"
#include "rea_roguelike.hpp"
#include "userdata.hpp"

PORT_OVERRIDE void ShotMonicaMagic(float *position, float *direction, float scale) {
    char *effect_name;
    char *unused_name;
    int   effect_power;
    GetBattleCharaInfo()->equip[CHARA_EQUIP_SUB].GetEffectReadType(&effect_name, &unused_name, &effect_power);
    action_info.chara->effect_man->CreateEffSpt(effect_name, 0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    action_info.chara->effect_man->SetScriptVect2(direction, 0, -1);
    float tint = (float) effect_power / 255.0f;
    tint *= 1.5f;
    action_info.chara->effect_man->SetValue(0, tint, -1, -1);
    action_info.chara->effect_man->SetScriptTargetId(action_info.chara->target_no, -1, -1);
    CColPrim *prim = ColPrimMan.GetPrim();

    if (prim != NULL) {
        prim->SetDamage("\x83\x82\x83j\x83J\x96\x82\x96@", 0);
        prim->range = 500.0f;
        prim->range *= ReaRoguelikeFalloffScale(); // REA 0.0.0.32 Attack Range
        SetDamageParam(prim, 1);
        prim->damage = fptosi((float) prim->damage * scale);
        action_info.chara->effect_man->SetColPrim(prim, -1, -1);
        calcWeaponParam2(5, prim->param->hit_count);
    }

    sndSePlay(action_info.chara->sound_info.se_bank, 13, 0);
}

PORT_OVERRIDE void ShotNormalGun(float *position, float *direction) {
    action_info.chara->effect_man->CreateEffSpt("\x8F"
                                                "e\x92"
                                                "e",
                                                0, 0);
    action_info.chara->effect_man->SetScriptVect1(position, 0, -1);
    sceVu0ScaleVector(direction, direction, 20.0f);
    action_info.chara->effect_man->SetScriptVect2(direction, 0, -1);
    CColPrim *prim = ColPrimMan.GetPrim();

    if (prim != NULL) {
        prim->SetDamage("\x83\x86\x83\x8A\x83X\x8F"
                        "e\x8DU\x8C\x82",
                        0);
        prim->range = 300.0f;
        prim->range *= ReaRoguelikeFalloffScale(); // REA 0.0.0.32 Attack Range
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

PORT_OVERRIDE void ShotMachineGun(float *position, float *direction, char *damage_name, float damage) {
    MachineGun.Set(position, direction);
    CColPrim *prim = ColPrimMan.GetPrim();
    int       col_prim_id = -1;

    if (prim != NULL) {
        prim->SetDamage(damage_name, 0);
        prim->SetCoord(position, position, 5.0f);
        prim->range = damage;
        prim->range *= ReaRoguelikeFalloffScale(); // REA 0.0.0.32 Attack Range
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

    if (owner->sound_info.loop_se != NULL) {
        owner->sound_info.loop_se->SeLoopPlayStop(owner->sound_info.se_bank, 5, 5, 13);
    }
}

PORT_OVERRIDE void ShotGrenadGun(float *position, float *direction) {
    float muzzle[4];
    sceVu0ScaleVector(muzzle, direction, 500.0f);
    sceVu0AddVector(muzzle, position, muzzle);
    direction[1] += 0.1f;
    CRocketLauncher *launcher = RocketLauncher.Get();

    if (launcher != NULL) {
        launcher->SetPos(position, muzzle, direction);
        launcher->target_chara = action_info.chara->target_no;
        launcher->speed = 20.0f;
        launcher->homing_delay = 4;
        launcher->homing_time = 30;
        CColPrim *prim = ColPrimMan.GetPrim();
        int       col_prim_id = -1;

        if (prim != NULL) {
            prim->SetDamage("\x83O\x83\x8C\x83l\x81[\x83hG", 0);
            prim->SetCoord(position, 5.0f);
            prim->range = 500.0f;
            prim->range *= ReaRoguelikeFalloffScale(); // REA 0.0.0.32 Attack Range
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

PORT_OVERRIDE void ShotLaserGun(float *position, float *direction, int type) {
    float muzzle[4];
    float target[4];
    sceVu0ScaleVector(muzzle, direction, 20.0f);
    sceVu0AddVector(muzzle, position, muzzle);
    sceVu0ScaleVector(target, direction, 500.0f);
    sceVu0AddVector(target, muzzle, target);
    CLaserGun *laser = LaserGun.Get();

    if (laser != NULL) {
        laser->SetPos(muzzle, target, direction);
        laser->target_chara = action_info.chara->target_no;
        laser->speed = 30.0f;
        laser->homing_delay = 99999;
        laser->homing_time = 0;
        laser->SetVisualCode(type);
        CColPrim *prim = ColPrimMan.GetPrim();
        int       col_prim_id = -1;

        if (prim != NULL) {
            prim->SetDamage("\x83\x8C\x81[\x83U\x81[G", 0);
            prim->SetCoord(muzzle, 5.0f);
            prim->range = 500.0f;
            prim->range *= ReaRoguelikeFalloffScale(); // REA 0.0.0.32 Attack Range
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
    float color_d;
    float color_b;
    float color_c;
    float color_a;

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

extern CScene *g_port_monster_script_scene;
extern CActiveMonster *nowMonster;

namespace {

void SetStackFloat(RS_STACKDATA *stack, float value) {
    if (stack->type == RS_PTR) {
        stack->val.p->val.f = value;
    }
}

} // namespace

float ReaAggroScale() {
    float scale = 1.0f;
    if (!g_rea_force_retail && ConfigGet().rea_mod) {
        scale = ConfigGet().rea_aggro_scale;
    }
    return scale * ReaRoguelikeStealthScale();
}

PORT_OVERRIDE int _GET_TARGET_DIST(RS_STACKDATA *stack, int argc) {
    float target_pos[4];
    float self_pos[4];

    if (argc != 1) {
        return 0;
    }

    if (g_port_monster_script_scene == nullptr || nowMonster == nullptr) {
        return 0;
    }

    CActionChara *target = (CActionChara *) g_port_monster_script_scene->GetCharacter(nowMonster->target_no);

    if (target == NULL) {
        return 0;
    }

    target->GetPosition(target_pos);
    nowMonster->GetPosition(self_pos);
    SetStackFloat(stack, ReaAggroRemap(mgDistVector(target_pos, self_pos), ReaAggroScale()));
    return 1;
}

// 0.0.0.33: the Attack Power pick. Every player attack (melee in CActionChara, every shot here and in actscript)
// takes its damage from SetDamageParam (retail ps2/src/maintex.cpp); this is the retail body with the damage
// scaled by ReaRoguelikeDamageScale (+5% per level, x2 at Lv 20; 1 with the pick at 0 or Roguelike off).
PORT_OVERRIDE void SetDamageParam(CColPrim *prim, int slot_no) {
    CBattleCharaInfo    *info = GetBattleCharaInfo();
    int                  damage;
    int                  mode = info->chr_no;
    BATTLE_WEAPON_PARAM *weapon_param = info->weapon_param;

    if (mode == 3) {
        prim->damage = weapon_param[slot_no].status[WEAPON_STAT_ATTACK];
    } else {
        damage = weapon_param[slot_no].status[WEAPON_STAT_ATTACK];
        int attack[2];
        info->GetNowWhp(slot_no, attack);
        if (attack[0] <= 0) {
            // 0.0.0.35a Limit Break: 0 here is the retail flat 1; with the pick, a share of the unbroken damage.
            damage = ReaRoguelikeLevel(ReaChoice::LimitBreak) > 0 ? ReaLimitBreakDamage(damage) : 0;
        }
        prim->damage = damage;
        for (int e = 0; e < 8; ++e) {
            prim->element[e] = info->weapon_param[slot_no].status[2 + e];
        }
        int status = info->GetSpecialStatus(slot_no);
        if ((status & WEAPON_SPECIAL_POISON) && iRand(10) != 1) {
            status &= ~WEAPON_SPECIAL_POISON;
        }
        if ((status & 8) && iRand(20) != 1) {
            status &= ~8;
        }
        prim->status = status;
    }
    if (const float scale = ReaRoguelikeDamageScale(); scale != 1.0f && prim->damage > 0) {
        prim->damage = static_cast<decltype(prim->damage)>(std::lround(static_cast<double>(prim->damage) * scale));
    }
    prim->attacker = mode;
}
