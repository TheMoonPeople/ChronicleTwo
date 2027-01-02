#include "options/rows.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>

#include "menuop.hpp"
#include "platform/input.hpp"

namespace options {
namespace {

// A zero width and height let the window manager choose the size.
constexpr std::array<DisplayModeSize, 6> kPresetSizes{
    {{.width = 0, .height = 0},
     {.width = 800, .height = 600},
     {.width = 1024, .height = 768},
     {.width = 1280, .height = 720},
     {.width = 1280, .height = 960},
     {.width = 1920, .height = 1080}}
};

/** Display modes available when the menu opened. */
std::vector<DisplayModeSize> g_display_modes;

// Most of the save's options store zero for on.
constexpr PlateChoice kOnIsZero[]{
    {.plate = Plate::On,  .value = 0},
    {.plate = Plate::Off, .value = 1}
};
constexpr PlateChoice kOnIsOne[]{
    {.plate = Plate::On,  .value = 1},
    {.plate = Plate::Off, .value = 0}
};
constexpr PlateChoice kNormalIsZero[]{
    {.plate = Plate::Normal, .value = 0},
    {.plate = Plate::Fast,   .value = 1}
};

constexpr PlateChoice kAudioOutput[]{
    {.plate = Plate::Stereo, .value = 0},
    {.plate = Plate::Mono,   .value = 1}
};
constexpr PlateChoice kMapSizes[]{
    {.plate = Plate::One,   .value = SV_CONFIG_MAP_OFF  },
    {.plate = Plate::Two,   .value = SV_CONFIG_MAP_SMALL},
    {.plate = Plate::Three, .value = SV_CONFIG_MAP_LARGE}
};

template <auto Member>
void Default(Config &c) {
    c.*Member = Config{}.*Member;
}

template <auto Member>
Row Choice(const char *key, const char *label, const char *help, const std::vector<std::string> &names) {
    using Value = std::remove_cvref_t<decltype(Config{}.*Member)>;
    Row row{.key = key, .label = label, .help = help};
    row.value = [names](const Config &c) { return names.at(static_cast<int>(c.*Member)); };
    row.step = [names](Config &c, int direction) {
        const int n = static_cast<int>(names.size());
        c.*Member = static_cast<Value>((static_cast<int>(c.*Member) + direction + n) % n);
    };
    row.reset = Default<Member>;
    return row;
}

/**
 * Adds On and Off buttons to a two-state setting.
 */
Row WithToggleButtons(Row row, bool (*on)(const Config &)) {
    row.choices = kOnIsOne;
    row.get = [on](const Config &c, const SV_CONFIG_OPTION &) { return on(c) ? 1 : 0; };
    row.set = [on, step = row.step](Config &c, SV_CONFIG_OPTION &, int value) {
        if (on(c) != (value != 0)) {
            step(c, 1);
        }
    };
    return row;
}

template <auto Member>
Row Toggle(const char *key, const char *label, const char *help) {
    Row row{.key = key, .label = label, .help = help};
    row.value = [](const Config &c) { return c.*Member ? "On" : "Off"; };
    row.step = [](Config &c, int) { c.*Member = !(c.*Member); };
    row.reset = Default<Member>;
    return WithToggleButtons(std::move(row), [](const Config &c) { return c.*Member; });
}

template <auto Member>
Row Number(const char *key, const char *label, const char *help, const std::vector<double> &values,
           double display_scale = 1.0, const char *suffix = "") {
    Row row{.key = key, .label = label, .help = help};
    row.value = [display_scale, suffix](const Config &c) {
        const double n = c.*Member;
        if (n == 0 && std::string_view(suffix) == " FPS") {
            return std::string("Unlimited");
        }
        return std::format("{:.3g}{}", n * display_scale, suffix);
    };
    row.step = [values](Config &c, int direction) {
        // Start from the exact value so a custom setting never skips the nearest preset.
        const double current = c.*Member;
        if (direction > 0) {
            for (double n : values) {
                if (n > current + 0.00001) {
                    c.*Member = n;
                    return;
                }
            }
        } else {
            for (double value : std::views::reverse(values)) {
                if (value < current - 0.00001) {
                    c.*Member = value;
                    return;
                }
            }
        }
    };
    row.reset = Default<Member>;
    return row;
}

/**
 * Makes a number row a slider over its presets.
 */
template <auto Member>
Row Slider(const char *key, const char *label, const char *help, const std::vector<double> &values,
           double display_scale = 1.0, const char *suffix = "") {
    Row row = Number<Member>(key, label, help, values, display_scale, suffix);
    row.stops = static_cast<int>(values.size());
    row.stop = [values](const Config &c) {
        const auto above = std::ranges::find_if(values, [&](double n) { return n > c.*Member + 0.00001; });
        return std::max(0, static_cast<int>(above - values.begin()) - 1);
    };
    row.set_stop = [values](Config &c, int stop) { c.*Member = values.at(static_cast<std::size_t>(stop)); };
    return row;
}

/**
 * Builds a row for an option kept in the save, drawn with the retail buttons.
 */
template <auto Member>
Row Saved(const char *key, const char *label, const char *help, std::span<const PlateChoice> choices) {
    using Value = std::remove_cvref_t<decltype(SV_CONFIG_OPTION{}.*Member)>;
    Row row{.key = key, .label = label, .help = help, .choices = choices};
    row.get = [](const Config &, const SV_CONFIG_OPTION &save) { return static_cast<int>(save.*Member); };
    row.set = [](Config &, SV_CONFIG_OPTION &save, int value) { save.*Member = static_cast<Value>(value); };
    return row;
}

/**
 * Keeps enemy health and anger indicators visible or hidden together.
 */
Row EnemyHp() {
    Row row = Saved<&SV_CONFIG_OPTION::enemy_hp>("save.enemy_hp", "Enemy HP", "Shows enemies' life and anger in dungeons.", kOnIsZero);
    row.set = [](Config &, SV_CONFIG_OPTION &save, int value) {
        save.enemy_hp = value;
        save.anger_counter = value;
    };
    return row;
}

/**
 * Routes controller audio to the main speakers at zero volume.
 */
Row ControllerVolume() {
    Row row = Slider<&Config::controller_volume>("audio.controller_volume", "Controller volume", "At 0%, DualSense sounds use the main speakers.", {0, .1, .2, .3, .4, .5, .6, .7, .8, .9, 1, 1.25, 1.5, 1.75, 2}, 100, "%");
    row.value = [value = row.value](const Config &c) { return c.dualsense_speaker ? value(c) : "0%"; };
    row.stop = [stop = row.stop](const Config &c) { return c.dualsense_speaker ? stop(c) : 0; };
    row.step = [step = row.step](Config &c, int direction) {
        if (!c.dualsense_speaker) {
            if (direction < 0) {
                return;
            }
            c.controller_volume = 0;
        }
        step(c, direction);
        c.dualsense_speaker = c.controller_volume > 0.0f;
    };
    row.set_stop = [set_stop = row.set_stop](Config &c, int stop) {
        set_stop(c, stop);
        c.dualsense_speaker = c.controller_volume > 0.0f;
    };
    row.reset = [](Config &c) {
        Default<&Config::controller_volume>(c);
        Default<&Config::dualsense_speaker>(c);
    };
    return row;
}

/**
 * Lets players choose the original button symbols or a device layout.
 */
Row ButtonSymbols() {
    Row row = Choice<&Config::glyph_device>("input.glyph_device", "Button symbols", "Auto follows the device in use.", {"Auto", "PS3", "PS4", "PS5", "PS5 color", "Xbox", "Switch", "Steam Deck", "Steam Controller", "Keyboard"});
    row.value = [value = row.value](const Config &c) { return c.glyphs_new ? value(c) : std::string("Original"); };
    row.step = [](Config &c, int direction) {
        // The original symbols come before the first style.
        constexpr int count = static_cast<int>(ConfigGlyphDevice::Keyboard) + 2;
        const int     current = c.glyphs_new ? static_cast<int>(c.glyph_device) + 1 : 0;
        const int     next = (current + direction + count) % count;
        c.glyphs_new = next != 0;
        c.glyph_device = static_cast<ConfigGlyphDevice>(std::max(0, next - 1));
    };
    row.reset = [](Config &c) {
        Default<&Config::glyphs_new>(c);
        Default<&Config::glyph_device>(c);
    };
    return row;
}

// V-sync on presents in FIFO order; off presents at once and may tear.
Row VSync() {
    Row row{.key = "video.vsync", .label = "V-sync", .help = "Syncs frames with the display to prevent tearing."};
    row.value = [](const Config &c) { return std::string(c.present_mode == ConfigPresentMode::Fifo ? "On" : "Off"); };
    row.step = [](Config &c, int) {
        c.present_mode = c.present_mode == ConfigPresentMode::Fifo ? ConfigPresentMode::Immediate : ConfigPresentMode::Fifo;
    };
    row.reset = Default<&Config::present_mode>;
    return WithToggleButtons(std::move(row), [](const Config &c) { return c.present_mode == ConfigPresentMode::Fifo; });
}

// Steps a value through a list of presets, keeping a hand-edited value until the row is changed.
template <auto Member>
void StepPreset(Config &c, int direction, std::span<const float> values) {
    const float current = c.*Member;
    if (direction > 0) {
        const auto next = std::ranges::find_if(values, [&](float v) { return v > current + 0.0001f; });
        c.*Member = next != values.end() ? *next : values.front();
    } else {
        const auto previous = std::ranges::find_if(std::views::reverse(values), [&](float v) { return v < current - 0.0001f; });
        c.*Member = previous != std::views::reverse(values).end() ? *previous : values.back();
    }
}

// 0 keeps the game's own projection; the presets follow it.
constexpr std::array<float, 21> kFovPresets{0, 40, 44, 48, 56, 60, 64, 68, 72, 76, 80, 84, 88, 92, 96, 100, 104, 108, 112, 116, 120};

Row FieldOfView() {
    Row row{.key = "video.fov", .label = "Field of view", .help = "Sets how much you can see. The default is 52°."};
    row.value = [](const Config &c) { return c.fov == 0.0f ? std::string("Original") : std::format("{:.0f}°", c.fov); };
    row.step = [](Config &c, int direction) { StepPreset<&Config::fov>(c, direction, kFovPresets); };
    row.reset = Default<&Config::fov>;
    return row;
}

constexpr std::array<float, 10> kRenderScalePresets{0, 0.75f, 1, 1.25f, 1.5f, 1.75f, 2, 2.5f, 3, 4};

Row RenderScale() {
    Row row{.key = "video.render_scale", .label = "Render resolution", .help = "Auto matches the display. Lower values reduce GPU load."};
    row.value = [](const Config &c) { return c.render_scale == 0.0f ? std::string("Auto") : std::format("{:.0f}p", 480.0f * c.render_scale); };
    row.step = [](Config &c, int direction) { StepPreset<&Config::render_scale>(c, direction, kRenderScalePresets); };
    row.reset = Default<&Config::render_scale>;
    return row;
}

Row WindowSize() {
    Row row{.key = "video.width", .label = "Window size", .help = "Sets the size of the game window in windowed mode."};
    row.value = [](const Config &c) {
        if (c.window_width == 0 && c.window_height == 0) {
            return std::string("Auto");
        }
        return std::format("{} x {}", c.window_width, c.window_height);
    };
    row.step = [](Config &c, int direction) {
        auto       sizes = ResolutionList(g_display_modes, c.window_width, c.window_height);
        const auto it = std::ranges::find_if(sizes, [&](auto s) {
            return s.width == c.window_width && s.height == c.window_height;
        });
        const int  index = it == sizes.end() ? 0 : static_cast<int>(it - sizes.begin());
        auto       next = sizes[(index + direction + sizes.size()) % sizes.size()];
        c.window_width = next.width;
        c.window_height = next.height;
    };
    row.reset = [](Config &c) {
        Default<&Config::window_width>(c);
        Default<&Config::window_height>(c);
    };
    return row;
}

/**
 * Names a binding action for the Bindings section.
 */
std::string ActionLabel(std::string_view action) {
    static constexpr std::pair<std::string_view, const char *> names[] = {
        {"cross",         "Cross"        },
        {"circle",        "Circle"       },
        {"square",        "Square"       },
        {"triangle",      "Triangle"     },
        {"up",            "D-pad up"     },
        {"down",          "D-pad down"   },
        {"left",          "D-pad left"   },
        {"right",         "D-pad right"  },
        {"start",         "Start"        },
        {"select",        "Select"       },
        {"l1",            "L1"           },
        {"r1",            "R1"           },
        {"l2",            "L2"           },
        {"r2",            "R2"           },
        {"l3",            "L3"           },
        {"r3",            "R3"           },
        {"lx-",           "Move left"    },
        {"lx+",           "Move right"   },
        {"ly-",           "Move forward" },
        {"ly+",           "Move back"    },
        {"rx-",           "Look left"    },
        {"rx+",           "Look right"   },
        {"ry-",           "Look up"      },
        {"ry+",           "Look down"    },
        {"walk",          "Walk"         },
        {"zoom_reset",    "Reset zoom"   },
        {"gyro_hold",     "Gyro hold"    },
        {"quick_loadout", "Quick loadout"},
    };
    for (auto [name, text] : names) {
        if (action == name) {
            return text;
        }
    }
    return std::string(action);
}

/**
 * Builds a row for each action that a key, a mouse button or a controller button can be bound to.
 */
std::vector<Row> Bindings() {
    std::vector<Row> rows;
    for (const auto &info : InputActions()) {
        // Development shortcuts are bound in config.json only.
        static constexpr std::string_view development[] = {"developer_menu", "debug_menu", "mode_debug_menu", "fps_toggle"};
        if (info.whole_axis || std::ranges::contains(development, info.action)) {
            continue;
        }
        // Gyro requires a controller. Reset zoom only applies to mouse wheel zoom.
        rows.push_back({.key = "input.bindings." + std::string(info.action), .label = ActionLabel(info.action), .help = "Select a binding and confirm to change it.", .action = std::string(info.action), .keyboard = info.action != "gyro_hold", .pad = info.pad && info.action != "zoom_reset"});
    }
    return rows;
}

/**
 * Names a physical controller button for each supported layout family.
 */
struct PadButtonNames {
    std::string_view button;      /**< Identifies the SDL controller button. */
    const char      *playstation; /**< Names the button on a PlayStation controller. */
    const char      *xbox;        /**< Names the button on an Xbox controller. */
    const char      *nintendo;    /**< Names the button on a Nintendo controller. */
};

// By SDL's names, which are the places of a pad with the Xbox layout: on a Nintendo pad the bottom button is B.
// clang-format off
constexpr PadButtonNames kPadButtonNames[] = {
    {.button = "a", .playstation = "Cross", .xbox = "A", .nintendo = "B"},
    {.button = "b", .playstation = "Circle", .xbox = "B", .nintendo = "A"},
    {.button = "x", .playstation = "Square", .xbox = "X", .nintendo = "Y"},
    {.button = "y", .playstation = "Triangle", .xbox = "Y", .nintendo = "X"},
    {.button = "back", .playstation = "Share", .xbox = "View", .nintendo = "Minus"},
    {.button = "guide", .playstation = "PS", .xbox = "Guide", .nintendo = "Home"},
    {.button = "start", .playstation = "Options", .xbox = "Menu", .nintendo = "Plus"},
    {.button = "leftstick", .playstation = "L3", .xbox = "LS", .nintendo = "LS"},
    {.button = "rightstick", .playstation = "R3", .xbox = "RS", .nintendo = "RS"},
    {.button = "leftshoulder", .playstation = "L1", .xbox = "LB", .nintendo = "L"},
    {.button = "rightshoulder", .playstation = "R1", .xbox = "RB", .nintendo = "R"},
    {.button = "lefttrigger", .playstation = "L2", .xbox = "LT", .nintendo = "ZL"},
    {.button = "righttrigger", .playstation = "R2", .xbox = "RT", .nintendo = "ZR"},
    {.button = "dpup", .playstation = "D-pad up", .xbox = "D-pad up", .nintendo = "D-pad up"},
    {.button = "dpdown", .playstation = "D-pad down", .xbox = "D-pad down", .nintendo = "D-pad down"},
    {.button = "dpleft", .playstation = "D-pad left", .xbox = "D-pad left", .nintendo = "D-pad left"},
    {.button = "dpright", .playstation = "D-pad right", .xbox = "D-pad right", .nintendo = "D-pad right"},
    {.button = "touchpad", .playstation = "Touchpad", .xbox = "Touchpad", .nintendo = "Touchpad"},
    {.button = "misc1", .playstation = "Mute", .xbox = "Share", .nintendo = "Capture"},
    {.button = "paddle1", .playstation = "Paddle 1", .xbox = "Paddle 1", .nintendo = "Paddle 1"},
    {.button = "paddle2", .playstation = "Paddle 2", .xbox = "Paddle 2", .nintendo = "Paddle 2"},
    {.button = "paddle3", .playstation = "Paddle 3", .xbox = "Paddle 3", .nintendo = "Paddle 3"},
    {.button = "paddle4", .playstation = "Paddle 4", .xbox = "Paddle 4", .nintendo = "Paddle 4"},
    {.button = "misc2", .playstation = "Misc 2", .xbox = "Misc 2", .nintendo = "Misc 2"},
    {.button = "misc3", .playstation = "Misc 3", .xbox = "Misc 3", .nintendo = "Misc 3"},
    {.button = "misc4", .playstation = "Misc 4", .xbox = "Misc 4", .nintendo = "Misc 4"},
    {.button = "misc5", .playstation = "Misc 5", .xbox = "Misc 5", .nintendo = "Misc 5"},
    {.button = "misc6", .playstation = "Misc 6", .xbox = "Misc 6", .nintendo = "Misc 6"},
};
// clang-format on

/**
 * Finds the display names of a physical controller button.
 */
const PadButtonNames *FindPadButton(std::string_view button) {
    for (const auto &names : kPadButtonNames) {
        if (names.button == button) {
            return &names;
        }
    }
    return nullptr;
}

/**
 * Reports whether an action owns a gamepad button rather than a shared host shortcut.
 */
bool PadButtonAction(std::string_view action) {
    const auto actions = InputActions();
    const auto known = std::ranges::find(actions, action, &InputActionInfo::action);
    return known != actions.end() && known->pad && !known->host;
}

/**
 * Returns an action's configured or active controller buttons.
 */
std::vector<std::string> PadNames(const Config &config, std::string_view action) {
    const auto it = std::ranges::find(config.pad_bindings, action, &ConfigKeyBinding::action);
    return it != config.pad_bindings.end() ? it->keys : InputPadBindingNames(action);
}

/**
 * Stores an action's controller buttons in the pending configuration.
 */
void SetPadNames(Config &config, std::string_view action, std::vector<std::string> names) {
    auto it = std::ranges::find(config.pad_bindings, action, &ConfigKeyBinding::action);
    if (it == config.pad_bindings.end()) {
        config.pad_bindings.push_back({.action = std::string(action), .keys = std::move(names)});
    } else {
        it->keys = std::move(names);
    }
}

/**
 * Moves conflicting pad-button bindings to the replaced buttons when a binding is reassigned.
 */
void TakeFromOthers(Config &config, std::string_view action, const std::vector<std::string> &taken,
                    const std::vector<std::string> &previous) {
    if (!PadButtonAction(action)) {
        return;
    }
    const auto is_taken = [&](const std::string &name) { return std::ranges::find(taken, name) != taken.end(); };
    for (const auto &info : InputActions()) {
        if (info.action == action || !PadButtonAction(info.action)) {
            continue;
        }
        auto names = PadNames(config, info.action);
        if (std::erase_if(names, is_taken) == 0) {
            continue;
        }
        if (names.empty()) {
            std::ranges::copy_if(previous, std::back_inserter(names), [&](const std::string &name) { return !is_taken(name); });
        }
        SetPadNames(config, info.action, std::move(names));
    }
}

/**
 * Identifies settings unavailable on iOS and Switch.
 */
bool DesktopOnly(std::string_view key) {
    static constexpr std::string_view keys[] = {
#ifdef __SWITCH__
        "video.interpolation",
        "video.aspect",
        "video.max_fps",
#endif
        "video.fullscreen",
        "video.width",
        "video.vsync",
        "audio.controller_volume",
        "input.mouse_sensitivity",
        "input.mouse_invert_y",
        "input.mouse_capture",
        "input.mouse_zoom",
    };
    return std::ranges::find(keys, key) != std::end(keys);
}

std::vector<Page> MakePages() {
    // clang-format off
    std::vector<Page> pages{
        {.name = "Video", .rows = {
            Choice<&Config::fullscreen>("video.fullscreen", "Window mode", "Fullscreen uses the desktop's resolution.", {"Windowed", "Fullscreen"}),
            WindowSize(),
            VSync(),
            Number<&Config::max_fps>("video.max_fps", "Frame rate limit", "Sets the maximum frames per second.", {0, 30, 50, 60, 75, 90, 100, 120, 144, 165, 180, 240, 360}, 1, " FPS"),
            Toggle<&Config::interpolation>("video.interpolation", "Motion smoothing", "Adds frames between game updates for smoother motion."),
            Choice<&Config::aspect>("video.aspect", "Aspect ratio", "Auto fills the window. 4:3 adds bars at the sides.", {"Auto", "4:3"}),
            RenderScale(),
            FieldOfView(),
            Slider<&Config::camera_distance>("input.camera_distance", "Camera distance", "Sets how far behind you the camera follows.", {.5, .6, .7, .8, .9, 1, 1.1, 1.2, 1.3, 1.4, 1.5, 1.75, 2}, 100, "%"),
            Saved<&SV_CONFIG_OPTION::dof_off>("save.dof", "Background blur", "Blurs distant objects in dungeons.", kOnIsOne),
            Toggle<&Config::show_fps>("video.show_fps", "Show FPS", "Shows frames and game updates per second."),
        }},
        {.name = "Audio", .rows = {
            Slider<&Config::master_volume>("audio.master_volume", "Master volume", "All sound, including music and movies.", {0, .05, .1, .15, .2, .25, .3, .35, .4, .45, .5, .55, .6, .65, .7, .75, .8, .85, .9, .95, 1}, 100, "%"),
            Saved<&SV_CONFIG_OPTION::sound_mode>("save.sound_mode", "Audio output", "Mono plays the same sound on both sides.", kAudioOutput),
            Choice<&Config::soundtrack>("audio.soundtrack", "Soundtrack", "Custom music starts with the next track.", {"PS2", "Custom"}),
            ControllerVolume(),
        }},
        {.name = "Controls", .rows = {
            Slider<&Config::mouse_sensitivity>("input.mouse_sensitivity", "Mouse sensitivity", "How far the camera turns with the mouse.", {.01, .025, .05, .075, .1, .15, .2, .3, .5, .75, 1}),
            Toggle<&Config::mouse_invert_y>("input.mouse_invert_y", "Invert mouse Y", "Reverses up and down when moving the mouse."),
            Toggle<&Config::mouse_zoom>("input.mouse_zoom", "Mouse wheel zoom", "Scroll to zoom in or out while walking."),
            Toggle<&Config::mouse_capture>("input.mouse_capture", "Capture mouse", "Keeps the pointer inside the game."),
            Slider<&Config::stick_sensitivity>("input.stick_sensitivity", "Stick sensitivity", "Adjusts how much the sticks respond to movement.", {.5, .75, 1, 1.1, 1.2, 1.33, 1.5, 1.75, 2, 2.5, 3}),
            Saved<&SV_CONFIG_OPTION::rot_normal>("save.camera_rotation", "Invert camera X", "Reverses left and right on the camera stick.", kOnIsZero),
            Toggle<&Config::stick_invert_y>("input.stick_invert_y", "Invert camera Y", "Swaps up and down on the right stick."),
            Saved<&SV_CONFIG_OPTION::eye_reverse>("save.camera_pitch", "Invert first-person Y", "Reverses up and down in first-person view.", kOnIsZero),
            Saved<&SV_CONFIG_OPTION::vibration>("save.vibration", "Vibration", "Lets the controller vibrate.", kOnIsZero),
            Slider<&Config::haptics_strength>("input.haptics_strength", "Haptics strength", "Strength of the DualSense haptics.", {0, .25, .5, .75, 1, 1.25, 1.5, 1.75, 2}, 100, "%"),
        }},
        {.name = "Bindings", .rows = Bindings()},
        {.name = "Interface", .rows = {
            Choice<&Config::language>("game.language", "Language", "Auto follows your system. Applies at the title screen.", {"Auto", "English", "French", "German", "Italian", "Spanish"}),
            Number<&Config::ui_scale>("video.ui_scale", "UI scale", "Size of menus and HUD. This menu stays at 100%.", {0.5, 0.65, 0.75, 0.85, 1, 1.1, 1.25, 1.5}, 100, "%"),
            ButtonSymbols(),
            Saved<&SV_CONFIG_OPTION::message_speed>("save.message_speed", "Message speed", "Fast shows each message at once.", kNormalIsZero),
            Saved<&SV_CONFIG_OPTION::caption_off>("save.captions", "Captions", "Shows subtitles during cutscenes.", kOnIsZero),
            Saved<&SV_CONFIG_OPTION::map>("save.map", "Dungeon map", "1 hides the map, 2 shows a small map and 3 a large one.", kMapSizes),
            Saved<&SV_CONFIG_OPTION::damage_off>("save.damage", "Damage numbers", "Shows how much damage each hit deals.", kOnIsZero),
            EnemyHp(),
            Saved<&SV_CONFIG_OPTION::monster_name>("save.monster_name", "Monster names", "Shows enemies' names in dungeons.", kOnIsZero),
            Saved<&SV_CONFIG_OPTION::cursor_save>("save.cursor_memory", "Remember selection", "Menus reopen where you left them.", kOnIsZero),
        }},
        {.name = "Gameplay", .rows = {
            Saved<&SV_CONFIG_OPTION::fast_time>("save.fast_time", "Clock speed", "Fast makes time pass 50% faster.", kNormalIsZero),
            Toggle<&Config::autosave>("game.autosave", "Autosave", "Saves when you enter a town or dungeon floor."),
            Toggle<&Config::auto_use_event_item>("game.auto_use_event_item", "Auto-use event items", "Uses the requested item when only one is needed."),
            Choice<&Config::spheda_handicap>("game.spheda_handicap", "Spheda handicap", "Adds extra shots to each Spheda hole.", {"Off", "+1", "+2", "+3", "+4", "+5"}),
            Toggle<&Config::floor_info_monsters>("game.floor_info_monsters", "Monster list", "Press Triangle on floor info to see its monsters."),
            Toggle<&Config::more_monsters>("game.more_monsters", "More monsters", "Allows up to 60 monsters on each new floor."),
            Toggle<&Config::transformation_stats>("game.transformation_stats", "Transformation stats", "Monster forms hit harder and share Monica's defence."),
            Toggle<&Config::transformation_exp>("game.transformation_exp", "Double badge EXP", "Doubles the EXP earned by the active badge."),
            Toggle<&Config::shared_badge_exp>("game.shared_badge_exp", "Shared badge EXP", "Other unlocked badges gain 25% of Monica's EXP."),
            Toggle<&Config::skip_intro>("game.skip_intro", "Skip startup logos", "Goes straight to the title screen."),
            Toggle<&Config::debug_mode>("game.debug_mode", "Debug mode", "Unlocks the debug menus. Restart to unlock them all."),
        }},
    };
    // clang-format on
    if (kHideDesktopOptions) {
        for (Page &page : pages) {
            std::erase_if(page.rows, [](const Row &row) { return DesktopOnly(row.key); });
        }
    }
    return pages;
}

} // namespace

std::span<const Page> Pages() {
    static const std::vector<Page> pages = MakePages();
    return pages;
}

bool StepRow(const Row &row, Config &config, int direction) {
    if (!row.step || direction == 0) {
        return false;
    }
    const Config before = config;
    row.step(config, direction > 0 ? 1 : -1);
    return before != config;
}

bool SetBinding(Config &config, std::string_view action, std::string_view key) {
    if (key.empty() || InputScancodeFromName(key) == InputScancodeFromName("Escape")) {
        return false;
    }
    const bool mouse = key.size() == 6 && key.starts_with("Mouse") && key[5] >= '1' && key[5] <= '5';
    if (InputScancodeFromName(key) < 0 && !mouse) {
        return false;
    }
    const auto actions = InputActions();
    const auto known = std::ranges::find(actions, action, &InputActionInfo::action);
    if (known == actions.end() || known->whole_axis) {
        return false;
    }
    auto it = std::ranges::find(config.key_bindings, action, &ConfigKeyBinding::action);
    if (it == config.key_bindings.end()) {
        config.key_bindings.push_back({.action = std::string(action), .keys = {std::string(key)}});
    } else {
        it->keys = {std::string(key)};
    }
    return true;
}

void ResetBinding(Config &config, std::string_view action) {
    std::erase_if(config.key_bindings, [&](const auto &b) { return b.action == action; });
}

bool SetPadBinding(Config &config, std::string_view action, std::string_view button) {
    const auto actions = InputActions();
    const auto known = std::ranges::find(actions, action, &InputActionInfo::action);
    if (known == actions.end() || !known->pad || FindPadButton(button) == nullptr) {
        return false;
    }
    std::vector<std::string> names{std::string(button)};
    const auto               previous = PadNames(config, action);
    if (previous == names) {
        return false;
    }
    SetPadNames(config, action, names);
    TakeFromOthers(config, action, names, previous);
    return true;
}

void ResetPadBinding(Config &config, std::string_view action) {
    const auto previous = PadNames(config, action);
    std::erase_if(config.pad_bindings, [&](const auto &b) { return b.action == action; });
    TakeFromOthers(config, action, InputPadBindingNames(action, true), previous);
}

std::string PadButtonName(std::string_view button, const Config &config) {
    auto device = config.glyphs_new ? config.glyph_device : ConfigGlyphDevice::Ps3;
    if (device == ConfigGlyphDevice::Auto || device == ConfigGlyphDevice::Keyboard) {
        switch (InputGamepadGlyphFamily()) {
            case InputGlyphFamily::Ps3:
                device = ConfigGlyphDevice::Ps3;
                break;
            case InputGlyphFamily::Ps5:
                device = ConfigGlyphDevice::Ps5;
                break;
            case InputGlyphFamily::Xbox:
            case InputGlyphFamily::SteamDeck:
            case InputGlyphFamily::SteamController:
                device = ConfigGlyphDevice::Xbox;
                break;
            case InputGlyphFamily::Switch:
                device = ConfigGlyphDevice::Switch;
                break;
            default:
                device = ConfigGlyphDevice::Ps4;
                break;
        }
    }
    const PadButtonNames *names = FindPadButton(button);
    if (names == nullptr) {
        return std::string(button);
    }
    if (device == ConfigGlyphDevice::Xbox || device == ConfigGlyphDevice::SteamDeck ||
        device == ConfigGlyphDevice::SteamController) {
        return names->xbox;
    }
    if (device == ConfigGlyphDevice::Switch) {
        return names->nintendo;
    }
    const bool ps3 = device == ConfigGlyphDevice::Ps3;
    if (button == "back") {
        if (ps3) {
            return "Select";
        }
        return device == ConfigGlyphDevice::Ps5 || device == ConfigGlyphDevice::Ps5Color ? "Create" : "Share";
    }
    if (button == "start" && ps3) {
        return "Start";
    }
    return names->playstation;
}

std::vector<DisplayModeSize> ResolutionList(std::span<const DisplayModeSize> modes, int width, int height) {
    std::vector<DisplayModeSize> sizes(kPresetSizes.begin(), kPresetSizes.end());
    for (auto size : modes) {
        if (size.width >= 640 && size.height >= 480) {
            sizes.push_back(size);
        }
    }
    if (width != 0 || height != 0) {
        sizes.push_back({.width = width, .height = height});
    }
    std::ranges::sort(sizes, [](auto a, auto b) { return std::pair(a.width, a.height) < std::pair(b.width, b.height); });
    const auto duplicates = std::ranges::unique(sizes, [](auto a, auto b) { return a.width == b.width && a.height == b.height; });
    sizes.erase(duplicates.begin(), duplicates.end());
    return sizes;
}

void ListResolutions() {
    g_display_modes = WindowDisplayModes();
}

std::string PadBindingLabel(std::string_view action, const Config &config) {
    std::string text;
    for (const std::string &button : InputPadBindingNames(action)) {
        text += text.empty() ? "" : ", ";
        text += Translate(PadButtonName(button, config));
    }
    return text.empty() ? std::string(Translate("None")) : text;
}

void ResetPage(const Page &page, Config &config, SV_CONFIG_OPTION &save) {
    SV_CONFIG_OPTION defaults{};
    InitSV_CONFIG_OPTION(&defaults);
    for (const Row &row : page.rows) {
        if (row.reset) {
            row.reset(config);
        } else if (row.set) {
            row.set(config, save, row.get(config, defaults));
        }
    }
}

int SelectedChoice(const Row &row, const Config &config, const SV_CONFIG_OPTION &save) {
    const auto lit = std::ranges::find(row.choices, row.get(config, save), &PlateChoice::value);
    return lit == row.choices.end() ? -1 : static_cast<int>(lit - row.choices.begin());
}

} // namespace options
