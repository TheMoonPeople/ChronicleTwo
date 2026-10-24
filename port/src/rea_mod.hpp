#pragma once

// REA mod (Rick's Dark Cloud 2 mod, see C:/REA/build/PORT_PLAN_REA.md) feature gates. Every REA change is
// active only while both game.rea_mod and its own game.rea_* key are on. ps2/src stays untouched.
#include "platform/config.hpp"

// Set by the test binary so the retail regression tests keep checking retail behaviour while the REA
// settings default on. A test of an REA feature clears it for its own scope (ReaModTestScope).
inline bool g_rea_force_retail = false;

inline bool ReaMod(bool Config::*feature) {
    if (g_rea_force_retail) {
        return false;
    }
    const Config &config = ConfigGet();
    return config.rea_mod && config.*feature;
}

// Lets one test exercise the REA features with the settings in ConfigGet().
struct ReaModTestScope {
    bool previous = g_rea_force_retail;
    ReaModTestScope() { g_rea_force_retail = false; }
    ~ReaModTestScope() { g_rea_force_retail = previous; }
};
