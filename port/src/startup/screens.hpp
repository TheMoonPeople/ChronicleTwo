#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

#include "startup/canvas.hpp"

namespace startup {

/**
 * Names the buttons of the setup menu from top to bottom.
 */
enum class SetupButton {
    Image,
    Folder,
    Quit
};

constexpr int kSetupButtons = 3;

/**
 * Describes what the setup menu shows.
 */
struct SetupView {
    SetupButton selected = SetupButton::Image; /**< Button the hand points at. */
    std::string error;                         /**< Why the last attempt failed, or empty. */
    float       seconds = 0.0f;                /**< Time the menu has been open, which sways the hand. */
};

/**
 * Holds the images of the setup menu.
 */
struct SetupArt {
    Art backdrop; /**< Workshop the retail hard disk installer opens on. */
    Art menu;     /**< Pause menu's sheet, with the title plate, a button frame and the hand. */
    Art panel;    /**< Retail installer's progress panel. */
};

/**
 * Reads the setup menu's images.
 */
SetupArt LoadSetupArt();
/**
 * Gives a button's place in the menus' space.
 */
Area SetupButtonArea(SetupButton button);
/**
 * Draws the menu that asks for the disc over its backdrop.
 */
void DrawSetup(Canvas &canvas, const SetupArt &art, const SetupView &view);
/**
 * Draws the progress panel with a heading, a figure at its right, a bar filled to a fraction and a line below.
 */
void DrawProgress(Canvas &canvas, const Art &panel, std::string_view heading, std::string_view figure, float fraction, std::string_view detail);
/**
 * Draws the extraction's stage and a bar filled to a fraction in a slim brass frame at the bottom of the painting.
 */
void DrawExtraction(Canvas &canvas, const SetupArt &art, std::string_view stage, float fraction);
/**
 * Draws the backdrop and logo behind the shader progress.
 */
void DrawShaderBackdrop(Canvas &canvas);

/**
 * Gives the disc image or folder to extract for a path the player chose: a folder that holds no disc files and a
 * single .iso stands for that image. Nothing where the path cannot be a disc.
 */
std::optional<std::filesystem::path> DiscSource(const std::filesystem::path &chosen);

/**
 * Shows how many shaders are ready while the renderer starts, once that has taken long enough to notice.
 */
void ShowShaderProgress(std::uint32_t done, std::uint32_t total);
/**
 * Clears the shader progress off the screen once the renderer has started.
 */
void CloseShaderProgress();

#ifndef __SWITCH__
/**
 * Asks for the disc in the game's window and extracts it into the data root, returning false if the player quits.
 */
bool RunSetup(const std::filesystem::path &root);
#endif

} // namespace startup
