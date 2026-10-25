#include "common.h"

#include <cstdio>
#include <string>

#include "character.hpp"
#include "dataread_port.hpp"
#include "log/log.hpp"
#include "monster.hpp"
#include "platform/model_assets.hpp"
#include "runscript.hpp"
#include "stubs/runscript_opcodes.hpp"

namespace {

int GetStackInt(RS_STACKDATA *stack) {
    if (stack->type == RS_FLOAT) {
        return static_cast<int>(stack->val.f);
    }

    return stack->val.i;
}

void SetStack(RS_STACKDATA *stack, float value) {
    if (stack->type == RS_PTR) {
        stack->val.p->val.f = value;
    }
}

} // namespace

// Port-side copy of the retail file-static nowScene, for opcodes overridden outside that file (rea_ranged.cpp).
CScene *g_port_monster_script_scene = nullptr;

/**
 * Runs a monster program while preserving suspended behavior through unsupported stun requests.
 */
PORT_OVERRIDE void CMonsterMan::RunScript(int index) {
    PortSetMonsterScriptScene(scene);
    g_port_monster_script_scene = scene;
    nowMonster = active[index];
    if (nowMonster == nullptr) {
        return;
    }

    const int script = nowMonster->req_prog;
    if (script != MONSTER_PROG_RUNNING) {
        if (nowMonster->mons_script.check_program(script) != 0) {
            nowMonster->mons_script.run(script);
            nowMonster->now_prog = script;
            nowMonster->req_prog = MONSTER_PROG_RUNNING;
        } else if (script == MONSTER_PROG_PIYORI) {
            // Monsters without a stun program hold their suspended behavior until the stun expires.
            nowMonster->piyori_mark = nowMonster->piyori_time;
            nowMonster->piyori.Set(nowMonster, nowMonster->piyori_mark);
            nowMonster->req_prog = MONSTER_PROG_RUNNING;
        }
        return;
    }

    if (nowMonster->piyori_mark > 0 && nowMonster->mons_script.check_program(MONSTER_PROG_PIYORI) == 0) {
        return;
    }
    nowMonster->mons_script.resume();
    if (nowMonster->mons_script.end != 0) {
        nowMonster->req_prog = MONSTER_PROG_MAIN;
    }
}

// Retail sums the entry address into an int; the uptr form of that sum in ps2/src does not compile identically under MWCC.
PORT_OVERRIDE int _GET_INDEXOBJ_SIZE(RS_STACKDATA *stack, int argument_count) {
    if (argument_count != 2) {
        return 0;
    }

    int object_index = GetStackInt(stack++);

    if (object_index == -1) {
        object_index = 0;
    }

    CHARA_ENTRY_OBJECT *object = &nowMonster->entry_object[object_index];
    SetStack(stack, object->size);
    return 1;
}

PORT_OVERRIDE int _LOAD_RESERV_IMG(RS_STACKDATA *stack, int argc) {
    if (argc != 2 || !nowMonster || !stack[1].val.s) {
        return 0;
    }
    const int slot = GetStackInt(stack);
    if (slot < 0 || slot >= 2) {
        return 0;
    }
    const auto path = DataReadAssetPath(stack[1].val.s);
    if (!path) {
        return 0;
    }
    std::string error;
    if (!model_assets::ReserveMonsterTextureDocument(*nowMonster, slot, *path, error)) {
        CT_LOG_ERROR(Gfx, "reserved monster texture: {}", error);
        return 0;
    }
    return 1;
}

PORT_OVERRIDE int _TRANS_RESERV_IMG(RS_STACKDATA *stack, int argument_count) {
    if (argument_count != 1 || !nowMonster) {
        return 0;
    }
    std::string error;
    return model_assets::ApplyReservedMonsterTexture(*nowMonster, GetStackInt(stack), error) ? 1 : 0;
}
