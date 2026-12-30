#pragma once

#include "mod_api.h"

#include <functional>
#include <span>
#include <string>
#include <string_view>

#include "gfx/gfx.hpp"

/**
 * Starts the native modules and start scripts of datapacks and calls modules at named places of the game (docs/MODS.md).
 */
namespace mod_host {

/**
 * The places where the game calls modules.
 */
enum class Hook {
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
    HeroShoot,    /**< "hero.shoot" */
    HeroFall,     /**< "hero.fall" */
    MonsterHit,   /**< "monster.hit" */
    Count,
};

/**
 * What "display.draw" and "display.drawn" tell of.
 */
enum class Display {
    Status,  /**< Health, items and weapons of the hero in front. */
    Loadout, /**< The panel of the quick loadout. */
};

/**
 * Looks at the corners of a flat picture that is about to be drawn and returns those to draw in their place, or none to
 * leave it out. They have to last until its next call. A module sets it on "display.draw" and takes it away on
 * "display.drawn"; mgPortDraw2D asks it.
 */
using Alter = std::span<const gfx::Vertex2D> (*)(gfx::Primitive primitive, std::span<const gfx::Vertex2D> vertices,
                                                 const gfx::TextureBinding &texture);
extern Alter alter;

/**
 * One function a module gives to scripts.
 */
struct Function {
    std::string name;               /**< Field of the table that require returns. */
    CtFunction  function = nullptr; /**< Function of the module. */
    void       *user = nullptr;     /**< Value the module wants back. */
};

/**
 * Forgets all modules and unloads them. The game keeps them until it ends; tests start with others.
 */
void Stop();

/**
 * Loads the allowed modules and runs the start scripts of the enabled datapacks, in load order.
 */
void Start();

/**
 * Calls the handlers of a hook with up to five numbers; true when one of them took over. A handler can change up to five
 * answers, and the last one that does has its way. Costs one comparison without handlers.
 */
bool Fire(Hook hook, std::span<const float> values = {}, std::span<float> answers = {});

/**
 * Returns the functions the module of a pack added, or nothing when no module of that name runs.
 */
std::span<const Function> Functions(std::string_view pack);

/**
 * Does something in the name of a pack, by its place in the load order; -1 for the game itself.
 */
void As(int pack, const std::function<void()> &work);

/**
 * Notes that a script function handed to a module belongs to the pack that runs now.
 */
void Own(int handle);

} // namespace mod_host
