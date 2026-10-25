#include "common.h"

#include "camera_control_port.hpp"
#include "first_person_walk.hpp"

#define CAMERA_CONTROL_USE_RETAIL_ASSIGNMENT
#include <cmath>

#include "cameracontrol.hpp"
#undef CAMERA_CONTROL_USE_RETAIL_ASSIGNMENT

#include <algorithm>
#include <cmath>
#include <numbers>

#include "camera_mouse.hpp"
#include "camera_zoom.hpp"
#include "rea_difficulty.hpp"
#include "rea_mod.hpp"
#include "dng_main.hpp"
#include "editctrl.hpp"
#include "editloop.hpp"
#include "gamepad.hpp"
#include "mainloop.hpp"
#include "mg_math.hpp"
#include "mglib_port.hpp"
#include "photo.hpp"
#include "platform/config.hpp"
#include "platform/input.hpp"
#include "scenesnd.hpp"
#include "subgame.hpp"
#include "vu0_lanes.hpp"

extern mgCCamera *PortContinuousEyeCamera;

namespace {
void MeasureControlPose(CCameraControl &camera) {
    sceVu0FVECTOR offset;
    sceVu0SubVector(offset, camera.next_ref, camera.next_pos);
    camera.distance = mgDistVector(offset);
    camera.height = -offset[1];
    camera.next_angle = std::atan2(-offset[0], -offset[2]);
    sceVu0SubVector(offset, camera.ref, camera.pos);
    camera.angle = std::atan2(-offset[0], -offset[2]);
}
} // namespace

CameraCtrlParam &CameraCtrlParam::operator=(const CameraCtrlParam &source) = default;

PORT_OVERRIDE void CCameraControl::MoveCamera(CPadControl *pad, float *player_rot, CCPoly *polys, int poly_count) {
    Control control{};
    if (pad) {
        if (!(rot_cancel & CAMERA_ROT_CANCEL_ANALOG)) {
            control.rot = -0.05f * pad->Analog(PAD_ANALOG_RIGHT_X_2);
        }
        if (!(rot_cancel & CAMERA_ROT_CANCEL_BUTTON)) {
            if (pad->Btn(PAD_BTN_L1_HELD)) {
                control.rot = 0.05f;
            }
            if (pad->Btn(PAD_BTN_R1_HELD)) {
                control.rot = -0.05f;
            }
        }
        if (rot_reverse) {
            control.rot = -control.rot;
        }
        control.height = -2.0f * pad->Analog(PAD_ANALOG_RIGHT_Y_2);
        control.rot_back = (pad->Btn(PAD_BTN_L2) || pad->Btn(PAD_BTN_CANCEL)) ? 1 : 0;
    }
    const InputMouseLook &look = InputGetMouseLook();
    static std::uint64_t  consumed_read = 0;
    const bool            fresh = look.read != consumed_read;
    consumed_read = look.read;
    const bool dungeon = GetNowLoopNo() == LOOP_DUNGEON;
    CScene    *scene = dungeon ? DngMainScene : GetMainScene();
    const bool walking = GetNowLoopNo() == LOOP_EDIT && !IsEditMode() && IsWalkMode();
    const bool owns = dungeon ? DungeonMouseCameraOwns(this, scene, pad, DngStatus, BattleAreaScene,
                                                       MainChara__2, SubGameRunning(), GamePad__2.key_lock,
                                                       DebugInfo.debug_camera != 0)
                              : TownMouseCameraOwns(this, scene, pad, walking, SubGameRunning(), GamePad__2.key_lock);
    float      stick_yaw = 0;
    float      stick_pitch = 0;
    if (owns) {
        const bool button_turn = !(rot_cancel & CAMERA_ROT_CANCEL_BUTTON) &&
                                 (pad->Btn(PAD_BTN_L1_HELD) || pad->Btn(PAD_BTN_R1_HELD));
        if (!button_turn) {
            stick_yaw = -control.rot;
            control.rot = 0;
        }
        stick_pitch = -0.01f * control.height;
        control.height = 0;
    }
    const bool reset = control.rot_back || (ConfigGet().mouse_zoom && look.zoom_reset);
    if (fresh && stick_yaw != 0 && !reset) {
        CancelRotBack();
    }
    // Wheel zoom has its own framing policy. Extending right-stick look parity
    // to player actions must not change which states can take over distance.
    const bool zoom_owns = owns && (!dungeon || (!MainChara__2->lock_on && MainChara__2->CheckRunEvent()));
    // A selected distance survives attacks and carrying, which only pause wheel
    // input; handing those ticks to retail would pull the eye in and back out.
    const bool                   zoom_keeps = owns && (!dungeon || !MainChara__2->lock_on);
    static CameraZoom            zoom;
    static CCameraControl       *zoom_camera = nullptr;
    static CScene               *zoom_scene = nullptr;
    static int                   zoom_map = -1;
    static int                   zoom_submap = -1;
    static int                   zoom_param = -1;
    static const DNG_FLOOR_SAVE *zoom_floor = nullptr;
    static int                   zoom_visit = -1;
    const auto                  *floor = dungeon ? NowFloorInfoPtr : nullptr;
    const int                    visit = floor ? floor->visit_count : -1;
    if (scene && (zoom_camera != this || zoom_scene != scene || zoom_map != scene->now_map_no ||
                  zoom_submap != scene->now_sub_map_no || zoom_param != active_param ||
                  zoom_floor != floor || zoom_visit != visit)) {
        zoom = {};
        zoom_camera = this;
        zoom_scene = scene;
        zoom_map = scene->now_map_no;
        zoom_submap = scene->now_sub_map_no;
        zoom_param = active_param;
        zoom_floor = floor;
        zoom_visit = visit;
    }
    if (zoom_owns) {
        zoom.Read(*this, fresh ? look.zoom : 0,
                  (fresh && look.zoom_reset) || control.rot_back, ConfigGet().mouse_zoom);
    }
    // game.rea_r3_zoom (REA mod, PS2 ISO mod 0.0.0.17): R3 in a dungeon steps 1x / 2x / 3x of the retail distance.
    static int zoom_r3 = 1;
    if (zoom_keeps && dungeon) {
        const int level = ReaR3ZoomLevel();
        if (level != zoom_r3 || (level > 1 && !zoom.active)) {
            zoom.StepRetail(*this, level);
            zoom_r3 = level;
        }
    }
    // game.rea_camera_collide_all (REA 0.0.0.27): the zoom path (with the characters' collision) also runs at 1x.
    if (zoom_keeps && !zoom.active && ReaMod(&Config::rea_camera_collide_all)) {
        zoom.StepRetail(*this, 1, true);
    }
    CameraCtrlParam *param = GetActiveParam();
    const float      rest_min_height = param->rest_min_height;
    const float      rest_max_height = param->rest_max_height;
    const int        saved_rot_cancel = rot_cancel;
    if (owns) {
        // Direct pitch stays where the player leaves it instead of springing
        // back toward a resting height through the follow camera's easing.
        param->rest_min_height = param->min_height;
        param->rest_max_height = param->max_height;
        // Retail skips obstacle avoidance while the camera turns; a mouse turn
        // is a turn too, or avoidance swings the eye back against it at walls.
        if (stick_yaw != 0 || (fresh && look.yaw != 0)) {
            rot_cancel |= CAMERA_ROT_CANCEL_AUTO_MOVE;
        }
    }
    // Other camera owners never inherit wheel zoom limits.
    if (zoom_keeps && zoom.active) {
        zoom.Move(*this, *scene, control, player_rot, polys, poly_count);
    } else {
        MoveCamera(&control, player_rot, polys, poly_count);
    }
    param->rest_min_height = rest_min_height;
    param->rest_max_height = rest_max_height;
    rot_cancel = saved_rot_cancel;

    // Stick deflection sets an angular rate per logic tick, with no queued turn
    // or distance-dependent acceleration. Follow movement keeps its own easing.
    const float yaw = look.yaw + stick_yaw;
    const float pitch = look.pitch + stick_pitch;
    if (!fresh || reset || !owns ||
        (yaw == 0 && pitch == 0) || !std::isfinite(yaw) || !std::isfinite(pitch)) {
        return;
    }

    // The retail collection encloses the old eye and cannot cover a mouse flick.
    // Collect the full current/pending orbit before turning or tilting.
    float radius = 5;
    for (const auto [eye, target] : {
             std::pair{pos,      ref     },
             std::pair{next_pos, next_ref}
    }) {
        float squared = 0;
        for (int i = 0; i < 3; ++i) {
            squared += (eye[i] - target[i]) * (eye[i] - target[i]);
        }
        radius = std::max(radius, std::sqrt(squared) + 5.0f);
    }
    const CameraCtrlParam *active = GetActiveParam();
    radius = std::max(radius, std::max(std::fabs(active->min_height), std::fabs(active->max_height)) +
                                  std::max(std::fabs(active->near_height), std::fabs(active->far_height)) +
                                  active->ground_space + 20.0f);
    if (!std::isfinite(radius)) {
        return;
    }
    mgVu0FBOX bounds{};
    for (int i = 0; i < 3; ++i) {
        bounds.min[i] = std::min(ref[i], next_ref[i]) - radius;
        bounds.max[i] = std::max(ref[i], next_ref[i]) + radius;
    }
    bounds.min[3] = bounds.max[3] = 1;
    CCPoly    orbit_polys[512];
    const int count = MouseCameraCollectPolys(*scene, bounds, orbit_polys, 512);
    // A full collector cannot prove that the corridor contains every polygon.
    if (count < 0 || count >= 512) {
        return;
    }
    if (MouseCameraYaw(*this, yaw, orbit_polys, count) != 0) {
        CancelRotBack();
    }
    MouseCameraPitch(*this, pitch, orbit_polys, count, zoom_keeps ? zoom.HeightScale(*this) : 1.0f);
    // Direct motion is checked against the camera's data; a far zoom also keeps
    // the walls only the characters' collision knows out of the drawn view.
    if (zoom_keeps && zoom.active) {
        zoom.KeepVisible(*this, *scene, polys, poly_count);
    }
}

// Retail body, with the height ratio divided as the EE FPU divides it.
PORT_OVERRIDE void CCameraControl::MoveCamera(Control *control, float *player_rot, CCPoly *polys, int poly_count) {
    CameraCtrlParam *active = nullptr;
    float            follow[4];
    float            follow_offset[4];
    float            to_target[4];
    float            direction[4];
    float            correction[4];
    float            distance = NAN;
    float            turn = NAN;
    float            rise = NAN;

    if (!control_on) {
        return;
    }

    active = GetActiveParam();
    GetFollow(follow);
    GetFollowOffset(follow_offset);
    sceVu0AddVector(next_ref, follow, follow_offset);
    sceVu0SubVector(to_target, next_ref, next_pos);
    to_target[1] = 0.0f;
    sceVu0Normalize(direction, to_target);
    mgZeroVector(correction);
    distance = mgDistVector(to_target);

    if (distance <= 0.0f) {
        distance = 1.0f;
        to_target[2] = 1.0f;
        direction[2] = 1.0f;
    }

    if (distance < active->min_dist) {
        sceVu0ScaleVector(correction, direction, distance - active->min_dist);
    }

    if (distance > active->max_dist) {
        sceVu0ScaleVector(correction, direction, distance - active->max_dist);
    }

    {
        float effective = NAN;
        float min_dist = active->min_dist;
        effective = min_dist;

        if (distance < min_dist) {
            effective = distance;
        }

        turn = (control->rot * min_dist) / effective;
    }

    if (turn != 0.0f) {
        Rotate(turn);
    }

    rise = control->height;
    active->height += rise;

    active->height = std::max(active->height, active->min_height);

    active->height = std::min(active->height, active->max_height);

    if (rise == 0.0f) {
        if (active->rest_min_height > active->height) {
            active->height += (active->rest_min_height - active->height) / 20.0f;
        }

        if (active->rest_max_height < active->height) {
            active->height += (active->rest_max_height - active->height) / 20.0f;
        }
    }

    {
        float near_distance = active->min_dist;
        float far_distance = active->max_dist;
        float near_height = active->near_height;
        float far_height = active->far_height;
        // Fishing's cast-point camera pins min_dist == max_dist. The EE FPU returns a signed FLT_MAX
        // there, which the equal heights then zero; a host division gives inf * 0 = NaN, the camera
        // is lost for good and the cast-point screen shows only the clear colour.
        float ratio = vu0::Div(distance - near_distance, far_distance - near_distance);
        correction[1] = vu0::Sat(near_height + vu0::Sat(ratio * (far_height - near_height)));
    }
    next_pos[1] = next_ref[1] + active->height;
    mgAddVector(next_pos, correction);

    if (control->rot_back && !(rot_cancel & CAMERA_ROT_CANCEL_ROT_BACK)) {
        RotBack(player_rot[1] - std::numbers::pi_v<float>);
    }

    if (rot_back) {
        float angle = mgAngleInterpolate(GetAngle(), rot_back_angle, 1.0f, 0);
        SetRotate(angle);

        if (mgAngleCmp(angle, rot_back_angle, 0.1f) == 0) {
            rot_back = false;
        }
    }

    if (!active->no_check) {
        CheckGround(polys, poly_count);

        if (turn != 0.0f || (rot_cancel & CAMERA_ROT_CANCEL_AUTO_MOVE)) {
            CheckCollision(polys, poly_count);
            return;
        }

        CheckCollision(polys, poly_count);
        AutoMove(polys, poly_count);
    }
}

PORT_OVERRIDE void CCameraControl::Step(int frames) {
    if (frames < 0 && PortContinuousEyeCamera != this) {
        mgPortCutCameraInterpolation();
    }
    // Preserve the controller/follow step before adding the native eye look.
    if (!control_on) {
        mgCCameraFollow::Step(frames);
    } else {
        if (frames < 0 && rot_back) {
            SetRotate(rot_back_angle);
        }
        mgCCamera::Step(frames);
        MeasureControlPose(*this);
    }
    if (GetNowLoopNo() != LOOP_DUNGEON || frames <= 0) {
        return;
    }
    const InputMouseLook &look = InputGetMouseLook();
    static std::uint64_t  consumed_eye_read = 0;
    if (look.read == consumed_eye_read) {
        return;
    }
    consumed_eye_read = look.read;
    DungeonFirstPersonWalk(*this);
    if (!DungeonMouseCameraOwns(this, DngMainScene, &PadCtrl, DngStatus, BattleAreaScene,
                                MainChara__2, SubGameRunning(), GamePad__2.key_lock,
                                DebugInfo.debug_camera != 0, true) &&
        !DungeonFirstPersonOwns(this)) {
        return;
    }
    // InitEyeCamera first disables follow, then the next gameplay update places
    // the eye at the character. Do not turn a leftover follow pose on entry.
    sceVu0FVECTOR eye;
    MainChara__2->GetPosition(eye);
    eye[1] += 28;
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(pos[i] - eye[i]) > 0.001f || std::fabs(next_pos[i] - eye[i]) > 0.001f) {
            return;
        }
    }
    if (MouseCameraEye(*this, viewAngleH__2, viewAngleV__2, look.yaw, look.pitch)) {
        mgCCamera::Step(0); // Refresh direction angles without another eased step.
        if (control_on) {
            MeasureControlPose(*this);
        } else {
            angle = next_angle = angle_h;
        }
    }
}
