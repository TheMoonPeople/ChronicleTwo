#pragma once

class CBattleCharaInfo;

namespace dc2::dungeon {

/**
 * Direction the stick of the acting hero pointed last; a sharp turn slows them down.
 */
extern float old_angle;

/**
 * A second hero that a module brings beside the one the player controls.
 */
struct Companion {
    int               number = -1;      /**< Character number, or -1 for nobody. */
    int               slot = 0;         /**< Character slot of the scene. */
    CBattleCharaInfo *battle = nullptr; /**< Health, weapons and states. */
};

/**
 * Character slot of the hero whose turn it is; 0 unless a module gives a companion a turn.
 */
extern int acting_slot;

/**
 * The second hero, if there is one.
 */
extern Companion companion;

/**
 * Reports whether a hero has no health left and no module helps them up.
 */
bool HeroFalls(CBattleCharaInfo &battle);

} // namespace dc2::dungeon
