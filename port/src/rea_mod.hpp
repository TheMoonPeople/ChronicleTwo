#pragma once

// REA mod (Rick's Dark Cloud 2 mod, see C:/REA/build/PORT_PLAN_REA.md) feature gates. Every REA change is
// active only while both game.rea_mod and its own game.rea_* key are on. ps2/src stays untouched.
#include "platform/config.hpp"

inline bool ReaMod(bool Config::*feature) {
    const Config &config = ConfigGet();
    return config.rea_mod && config.*feature;
}
