#pragma once

#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "platform/config.hpp"
#include "platform/window.hpp"
#include "savedata.hpp"

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

namespace options {

// iOS and Switch omit desktop window, mouse and speaker settings.
#if defined(__SWITCH__) || (defined(__APPLE__) && TARGET_OS_IPHONE)
inline constexpr bool kHideDesktopOptions = true;
#else
inline constexpr bool kHideDesktopOptions = false;
#endif

/**
 * Names the lettered buttons of the retail Options sheet.
 */
enum class Plate {
    On,
    Off,
    Normal,
    Fast,
    Stereo,
    Mono,
    One,
    Two,
    Three
};

/**
 * Pairs a lettered button with the value it gives its setting.
 */
struct PlateChoice {
    Plate plate; /**< Button drawn for the choice. */
    int   value; /**< Value the choice stores. */
};

/**
 * Describes one setting or input binding.
 */
struct Row {
    std::string                                                  key;              /**< Names the setting in config.json or the save's options. */
    std::string                                                  label;            /**< English label, which Translate looks up. */
    std::string                                                  help;             /**< English description, which Translate looks up. */
    std::function<std::string(const Config &)>                   value;            /**< Names the current value, for a setting of config.json. */
    std::function<void(Config &, int)>                           step;             /**< Moves to the next or previous value, for a setting of config.json. */
    std::function<void(Config &)>                                reset;            /**< Restores the default, for a setting of config.json. */
    int                                                          stops = 0;        /**< Positions of a slider, or 0 for any other control. */
    std::function<int(const Config &)>                           stop;             /**< Gives the slider position at or below the current value. */
    std::function<void(Config &, int)>                           set_stop;         /**< Moves the slider to a position. */
    std::span<const PlateChoice>                                 choices;          /**< Buttons of a setting drawn with the retail art. */
    std::function<int(const Config &, const SV_CONFIG_OPTION &)> get;              /**< Reads the value the buttons show. */
    std::function<void(Config &, SV_CONFIG_OPTION &, int)>       set;              /**< Stores a button's value. */
    std::string                                                  action;           /**< Input action of a binding row. */
    bool                                                         keyboard = false; /**< Whether the action takes a key or mouse button. */
    bool                                                         pad = false;      /**< Whether the action takes a controller button. */
};

/**
 * Holds one section of the Options menu.
 */
struct Page {
    const char      *name; /**< English name, which Translate looks up. */
    std::vector<Row> rows; /**< Settings in display order. */
};

/**
 * Looks up menu text in the current language and falls back to English.
 */
std::string_view Translate(std::string_view english);
/**
 * Converts UTF-8 text to the bytes the game's font draws in the current language.
 */
std::string FontText(std::string_view utf8);
/**
 * Returns the sections in display order.
 */
std::span<const Page> Pages();
/**
 * Moves one step in the requested direction and reports whether the value changed.
 */
bool StepRow(const Row &row, Config &config, int direction);
/**
 * Assigns a key or mouse button to an action.
 */
bool SetBinding(Config &config, std::string_view action, std::string_view key);
/**
 * Restores the default keyboard and mouse bindings for an action.
 */
void ResetBinding(Config &config, std::string_view action);
/**
 * Binds a controller button to an action and swaps conflicting pad-button bindings.
 */
bool SetPadBinding(Config &config, std::string_view action, std::string_view button);
/**
 * Restores an action's default controller buttons and swaps conflicting pad-button bindings.
 */
void ResetPadBinding(Config &config, std::string_view action);
/**
 * Names a physical controller button using the configured glyph style.
 */
std::string PadButtonName(std::string_view button, const Config &config);
/**
 * Combines preset, display and custom window sizes without duplicates.
 */
std::vector<DisplayModeSize> ResolutionList(std::span<const DisplayModeSize> modes, int width, int height);
/**
 * Refreshes the available window sizes when the menu opens.
 */
void ListResolutions();
/**
 * Names the controller buttons bound to an action.
 */
std::string PadBindingLabel(std::string_view action, const Config &config);
/**
 * Restores the defaults of every setting in a section.
 */
void ResetPage(const Page &page, Config &config, SV_CONFIG_OPTION &save);
/**
 * Returns the index of the current choice, or -1 if no choice matches.
 */
int SelectedChoice(const Row &row, const Config &config, const SV_CONFIG_OPTION &save);

} // namespace options
