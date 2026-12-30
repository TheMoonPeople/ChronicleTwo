#pragma once

#include "mod_api.h"

#include <span>
#include <string>
#include <string_view>

/**
 * Starts the native modules and start scripts of datapacks and calls modules at named places of the game (docs/MODS.md).
 */
namespace mod_host {

/**
 * The places where the game calls modules.
 */
enum class Hook {
    Frame, /**< "frame" */
    Count,
};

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
 * Calls the handlers of a hook. Costs one comparison without handlers.
 */
void Fire(Hook hook);

/**
 * Returns the functions the module of a pack added, or nothing when no module of that name runs.
 */
std::span<const Function> Functions(std::string_view pack);

} // namespace mod_host
