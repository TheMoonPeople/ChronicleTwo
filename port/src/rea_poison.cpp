#include "rea_poison.hpp"

#include "rea_mod.hpp"

bool ReaPoisonClears(float hp_now) {
    return ReaMod(&Config::rea_mod) && hp_now < kReaPoisonClearHp;
}