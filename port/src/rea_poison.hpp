#pragma once

// REA 0.0.0.35a (Rick 8:13 PM): poison never kills and clears itself once HP drops below 5.
constexpr float kReaPoisonClearHp = 5.0f;

// True when the poison tick should clear the poison status for a character now at hp_now.
bool ReaPoisonClears(float hp_now);