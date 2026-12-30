#pragma once

class CBattleCharaInfo;

/** Where the stick of the hero whose turn it is pointed last. A sharp turn slows them down. */
extern float old_angle;

/**
 * The game was written for one hero, in the first character slot of the dungeon. A module may bring another one, which
 * takes its turn after the first. Without a module nothing here changes.
 */
namespace heroes {

/**
 * A hero beside the one the player controls.
 */
struct Companion {
    int               number = -1;      /**< Character number, or -1 for nobody. */
    int               slot = 0;         /**< Character slot of the scene. */
    CBattleCharaInfo *battle = nullptr; /**< Health, weapons and states. */
};

extern int       acting;    /**< Character slot of the hero whose turn it is. */
extern Companion companion; /**< The other hero, if there is one. */

/**
 * Reports whether a hero has no health left and no module helps them up.
 */
bool Falls(CBattleCharaInfo &battle);

} // namespace heroes
