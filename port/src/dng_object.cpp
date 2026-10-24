#include "common.h"

#include "dng_object.hpp"
#include "mg_texture.hpp"
#include "mglib.hpp"
#include "rea_roguelike.hpp"

PORT_OVERRIDE void CRocketLauncherMan::Initialize(mgCFrame *model, int texture_id, mgCTexture *texture) {
    for (auto &shot : rocket) {
        shot.Initialize();
        shot.model = model;
        shot.tex_block = texture_id;
        shot.trail_texture = texture;
    }
}

PORT_OVERRIDE void CRocketLauncherMan::Draw() {
    for (auto &shot : rocket) {
        mgTexManager.ReloadTexture(shot.tex_block, static_cast<sceVif1Packet *>(nullptr));
        shot.Draw();
    }
}

PORT_OVERRIDE void CLaserGunMan::Initialize(mgCFrame *model, int texture_id, mgCTexture *texture) {
    for (auto &shot : laser) {
        shot.Initialize();
        shot.model = model;
        shot.tex_block = texture_id;
        shot.trail_texture = texture;
    }
}

PORT_OVERRIDE void CLaserGunMan::Draw() {
    for (auto &shot : laser) {
        mgTexManager.ReloadTexture(shot.tex_block, static_cast<sceVif1Packet *>(nullptr));
        shot.Draw();
    }
}

// REA 0.0.0.24 TEST, Attack Range: each level lengthens the life of the dungeon's gun shots by 5% (up to 2x at 20
// levels), so they fly 5% further at the same speed. Retail bodies otherwise.
PORT_OVERRIDE void CMachineGun::Set(float *position, float *direction) {
    int slot = -1;
    int tries = 0;

    do {
        index++;

        if (index >= MACHINE_GUN_BULLET_NUM) {
            index = 0;
        }

        int candidate = index;

        if (!active[candidate]) {
            slot = candidate;
            break;
        }

        tries++;
    } while (tries < MACHINE_GUN_BULLET_NUM);

    if (slot >= 0) {
        sceVu0CopyVector(start_pos[slot], position);
        sceVu0Normalize(direction, direction);
        sceVu0ScaleVectorXYZ(direction, direction, 40.0f);
        sceVu0CopyVector(velocity[slot], direction);
        sceVu0CopyVector(pos[slot], position);
        active[slot] = true;
        life[slot] = static_cast<int>(90.0f * ReaRoguelikeRangeScale() + 0.5f);
    }
}

PORT_OVERRIDE void CRocketLauncher::SetPos(float *start, float *target, float *direction) {
    int i;
    Initialize();
    sceVu0CopyVector(start_pos, start);
    sceVu0CopyVector(pos, start);
    sceVu0CopyVector(target_pos, target);
    sceVu0CopyVector(dir, direction);
    speed = 15.0f;
    state = SHOT_STATE_FIRED;
    trail_timer = 0;

    for (i = 0; i < ROCKET_TRAIL_NUM; i++) {
        sceVu0CopyVector(trail[i], pos);
    }

    trail_len = 0;
    homing_delay = 15;
    homing_time = 60;
    life = static_cast<int>(150.0f * ReaRoguelikeRangeScale() + 0.5f);
    draw_flags = SHOT_DRAW_MODEL | SHOT_DRAW_TRAIL;
}