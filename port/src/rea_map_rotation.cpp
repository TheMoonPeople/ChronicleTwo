#include "rea_map_rotation.hpp"

#include "platform/config.hpp"
#include "rea_mod.hpp"

namespace {
int  g_step = 0;
bool g_prev = false;
int  g_held = 0;
bool g_fired = false;
} // namespace

bool ReaMapRotationOn() { return ReaMod(&Config::rea_map_rotation); }
int  ReaMapStep() { return ReaMapRotationOn() ? g_step : 0; }
void ReaMapStepSet(int step) { g_step = ((step % kReaMapSteps) + kReaMapSteps) % kReaMapSteps; }
void ReaMapStepNext() { ReaMapStepSet(g_step + 1); }

float ReaMapScale() {
    const int s = ReaMapStep();
    return s >= 3 && s <= 5 ? 1.0f / 3.0f : 1.0f;
}

bool ReaMapHidden() { return ReaMapStep() == 6; }

int ReaMapAlpha(int alpha, bool large) {
    const int s = ReaMapStep();
    if (s == 6) {
        return large ? alpha : 0;
    }
    switch (s % 3) {
        case 1: return alpha / 2;
        case 2: return alpha / 4;
        default: return alpha;
    }
}

bool ReaL3FrameMode(int mode, bool on, bool l1) {
    const bool down = on && !g_prev;
    const bool up = !on && g_prev;
    g_prev = on;
    bool fire = false;
    switch (mode) {
        case REA_L3_SNAP_SAME:
            if (down) {
                ReaMapStepNext();
                fire = true;
            }
            break;
        case REA_L3_SNAP_L1:
            if (down) {
                if (l1) {
                    fire = true;
                } else {
                    ReaMapStepNext();
                }
            }
            break;
        default:
            if (down) {
                g_held = 0;
                g_fired = false;
            }
            if (on) {
                if (++g_held >= kReaL3HoldFrames && !g_fired) {
                    g_fired = true;
                    fire = true;
                }
            }
            if (up) {
                if (!g_fired) {
                    ReaMapStepNext();
                }
                g_held = 0;
                g_fired = false;
            }
            break;
    }
    return fire;
}

bool ReaL3Frame(bool on, bool l1) {
    if (!ReaMapRotationOn()) {
        const bool down = on && !g_prev;
        g_prev = on;
        return down;
    }
    return ReaL3FrameMode(ConfigGet().rea_l3_snap, on, l1);
}

void ReaL3Reset() {
    g_prev = false;
    g_held = 0;
    g_fired = false;
}

int ReaMapConfigFix(int map_config) { return ReaMapRotationOn() && map_config == 0 ? 1 : map_config; }
