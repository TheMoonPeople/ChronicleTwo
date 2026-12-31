#pragma once

#include "mod_api.h"

#include <cstdint>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>

#include "gfx/gfx.hpp"

class CMap;
struct CCPoly;
struct mgVu0FBOX;

/**
 * Starts the native modules and start scripts of datapacks and calls modules at named places of the game (docs/MODS.md).
 */
namespace dc2::mods {

/**
 * The places where the game calls modules.
 */
enum class Hook : std::uint8_t {
    Frame,        /**< "frame" */
    LockButton,   /**< "hero.lock_button" */
    ChooseTarget, /**< "hero.choose_target" */
    HeroDecide,   /**< "hero.decide" */
    HeroMove,     /**< "hero.move" */
    HeroThink,    /**< "hero.think" */
    HeroStep,     /**< "hero.step" */
    HeroTouch,    /**< "hero.touch" */
    HeroHit,      /**< "hero.hit" */
    HeroHurt,     /**< "hero.hurt" */
    HeroDraw,     /**< "hero.draw" */
    HeroShadow,   /**< "hero.shadow" */
    HeroEffect,   /**< "hero.effect" */
    HeroChange,   /**< "hero.change" */
    HeroReload,   /**< "hero.reload" */
    MonsterThink, /**< "monster.think" */
    DisplayDraw,  /**< "display.draw" */
    DisplayDrawn, /**< "display.drawn" */
    CameraMove,   /**< "camera.move" */
    CameraView,   /**< "camera.view" */
    DungeonReset, /**< "dungeon.reset" */
    PlaceReady,   /**< "place.ready" */
    PlaceLeave,   /**< "place.leave" */
    PlacePart,    /**< "place.part" */
    PlaceWalk,    /**< "place.walk" */
    PlaceDraw,    /**< "place.draw" */
    GameReady,    /**< "game.ready" */
    GameNext,     /**< "game.next" */
    Input,        /**< "input" */
    EventStart,   /**< "event.start" */
    ItemGet,      /**< "item.get" */
    HeroShoot,    /**< "hero.shoot" */
    HeroFall,     /**< "hero.fall" */
    MonsterHit,   /**< "monster.hit" */
    SaveWrite,    /**< "save.write" */
    SaveRead,     /**< "save.read" */
    SaveNew,      /**< "save.new" */
    Count,
};

/**
 * What "display.draw" and "display.drawn" tell of.
 */
enum class Display : std::uint8_t {
    Status,  /**< Health, items and weapons of the hero in front. */
    Loadout, /**< The panel of the quick loadout. */
};

/**
 * Returns the corners to draw instead of those of a flat picture, or none to leave it out. The result has to last until
 * the next call. A module sets the filter on "display.draw" and takes it away on "display.drawn".
 */
using DrawFilter = std::span<const gfx::Vertex2D> (*)(gfx::Primitive primitive, std::span<const gfx::Vertex2D> vertices,
                                                      const gfx::TextureBinding &texture);

/**
 * Filter that mgPortDraw2D asks, or null.
 */
extern DrawFilter draw_filter;

/**
 * Texture storage modules need beyond the game's own. They add to it while they start.
 */
struct TextureRoom {
    int blocks = 0;   /**< Blocks of textures after the game's 221. */
    int textures = 0; /**< Textures in them. */
};

/**
 * Extra texture storage of the next place that is entered.
 */
extern TextureRoom texture_room;

/**
 * Adds to or removes from the solid polygons of a map inside a box, for people (kind 1) or the camera (kind 3), and
 * returns how many there are then, at most max. A module that sets it calls the one that was there before.
 */
using CollisionFilter = int (*)(CMap &map, int kind, CCPoly *polys, int count, const mgVu0FBOX &box, int max);

/**
 * Filter that the collision queries of a map ask, or null.
 */
extern CollisionFilter collision_filter;

/**
 * Texts by name: the notes of modules, or the versions of packs by id.
 */
using Texts = std::map<std::string, std::string>;

/**
 * What a save holds for datapacks, including those that are not enabled now.
 */
struct SaveRecord {
    Texts notes; /**< Notes of modules and scripts, by name. */
    Texts packs; /**< Versions of the packs that changed the game, by folded id. */

    bool operator==(const SaveRecord &) const = default;
};

/**
 * Lets packs note how they stand and returns what a save has to hold for them.
 */
SaveRecord WriteSave();

/**
 * Takes over what a loaded save holds, reports packs that are missing or changed, and tells the packs.
 */
void ReadSave(SaveRecord record);

/**
 * Forgets the notes of the last game and tells the packs that a new one begins.
 */
void NewSave();

/**
 * One function that scripts can call.
 */
struct Function {
    std::string name;               /**< Field of the table that require returns. */
    CtFunction  function = nullptr; /**< Function to call. */
    void       *user = nullptr;     /**< Value the function gets back. */
};

/**
 * Leaves the pack whose code ran when the game last crashed out of this run. The data is indexed after it.
 */
void SkipCrashedPack();

/**
 * Loads the modules and runs the start scripts of the enabled datapacks in load order. A pack that fails is turned off
 * together with those that need it.
 */
void Start();

/**
 * Forgets all packs and unloads their modules, so that tests can start others.
 */
void Stop();

/**
 * Calls the handlers of a hook with up to five numbers; true when one of them took over. Handlers can change up to five
 * answers, and the next handler is told the change.
 */
bool Fire(Hook hook, std::span<const float> values = {}, std::span<float> answers = {});

/**
 * Returns the functions the module of a pack offers to scripts, or none when no such module runs.
 */
std::span<const Function> Functions(std::string_view pack);

/**
 * Returns the functions of require("@mod"), or none while no pack's code runs.
 */
std::span<const Function> ScriptFunctions();

/**
 * Returns the number of a started pack by its id, or -1 when there is none.
 */
int FindPack(std::string_view id);

/**
 * Runs work in the name of a pack; -1 names the game itself.
 */
void RunAs(int pack, const std::function<void()> &work);

/**
 * Makes the running pack the owner of a script function that was handed to a module.
 */
void OwnFunction(int handle);

} // namespace dc2::mods
