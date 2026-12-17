#pragma once

class CCharacter2;
class CMiniMapSymbol;
class CPreSprite;
struct Config;

/** Distance of the corner mini map from the screen's edges, in the game's 512x480 units. */
inline constexpr int kMinimapMargin = 20;

/** Side of a mini map tile at a scale of 1, in the game's units. */
inline constexpr float kMinimapTile = 16.0f;

/** A place on the screen, in the game's units. */
struct MinimapPoint {
    float x = 0.0f;
    float y = 0.0f;
};

/**
 * How the corner mini map lays the floor out on the screen: the world position in its middle and its scale.
 */
struct MinimapView {
    MinimapPoint middle;           /**< Screen position of the panel's middle. */
    float        world_x = 0.0f;   /**< World X shown in the middle. */
    float        world_z = 0.0f;   /**< World Z shown in the middle. */
    float        cell_w = 1.0f;    /**< Width of a map cell along X in world units. */
    float        cell_d = 1.0f;    /**< Depth of a map cell along Z in world units. */
    float        scale = 1.0f;     /**< Size of the map against the retail one's. */
    bool         new_icons = true; /**< Draws the port's icons instead of retail's dots and arrow. */

    /** Returns where a world position is on the screen. */
    [[nodiscard]] MinimapPoint Project(float x, float z) const;

    /** Centres and scales the map so that the cells between two world positions fill a panel of the given side. */
    void Fit(float min_x, float min_z, float max_x, float max_z, float side);
};

/**
 * Places the mini map in the bottom corner game.minimap_position names, at game.minimap_size.
 * Returns false, leaving the placement to retail's map option, when the position is the original one.
 */
bool PlaceCornerMinimap(CMiniMapSymbol &map, const Config &config);

/** Returns whether the minimap key has hidden the corner mini map. */
bool CornerMinimapHidden();

/** Moves to the next of Follow, Full floor and hidden, as the minimap key does. */
void StepCornerMinimap();

/** Polls game.minimap_key once a frame. */
void PortMinimapKey();

/** Returns the size of a symbol or arrow against its full one: it follows the map's scale only a little, to stay readable. */
float MinimapSymbolScale(const MinimapView &view);

/** Draws the corner mini map's panel and the floor's tiles around a world position. The caller anchors it. */
void DrawCornerMinimap(CMiniMapSymbol &map, const float *position);

/** Draws the icon of a MINIMAP_SYMBOL at a world position into an open run of untextured triangles. */
void DrawMinimapIcon(CPreSprite &prim, const MinimapView &view, int symbol, const float *position);

/** Draws the arrow at a character's place, pointing where it faces. */
void DrawMinimapArrow(const CMiniMapSymbol &map, CCharacter2 &chara);
