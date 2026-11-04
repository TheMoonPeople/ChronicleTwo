#include "options/rows.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

#include "platform/input.hpp"

namespace options {
namespace {

// {0, 0} is the desktop size.
constexpr std::array<DisplayModeSize, 6> kPresetSizes{
    {{.width = 0, .height = 0},
     {.width = 800, .height = 600},
     {.width = 1024, .height = 768},
     {.width = 1280, .height = 720},
     {.width = 1280, .height = 960},
     {.width = 1920, .height = 1080}}
};

std::vector<DisplayModeSize> g_sizes(kPresetSizes.begin(), kPresetSizes.end());

template <auto Member>
Row Choice(const char *key, const char *label, const char *help, const std::vector<std::string> &names) {
    using Value = std::remove_cvref_t<decltype(Config{}.*Member)>;
    Row row{.key = key, .label = label, .help = help};
    row.value = [names](const Config &c) {
        const int i = static_cast<int>(c.*Member);
        std::string name = names.at(i);
        // 0.0.0.28: an Off/On row's Off is the original game's value.
        if (names.size() == 2 && names[0] == "Off" && i == 0) {
            name += " (Original)";
        }
        return name;
    };
    row.step = [names](Config &c, int direction) {
        const int n = static_cast<int>(names.size());
        c.*Member = static_cast<Value>((static_cast<int>(c.*Member) + direction + n) % n);
    };
    if (names.size() >= 2 && names.size() <= 3) {
        row.choices = names;
        row.choice = [](const Config &c) { return static_cast<int>(c.*Member); };
        row.choose = [](Config &c, int index) { c.*Member = static_cast<Value>(index); };
    }
    return row;
}

// 0.0.0.32: an ON | OFF row (ON first). OFF is the original game.
template <auto Member>
Row OnOff(const char *key, const char *label, const char *help) {
    Row row{.key = key, .label = label, .help = help};
    row.value = [](const Config &c) { return std::string(c.*Member ? "ON" : "OFF (Original)"); };
    row.step = [](Config &c, int /*direction*/) { c.*Member = !(c.*Member); };
    row.choices = {"ON", "OFF"};
    row.choice = [](const Config &c) { return c.*Member ? 0 : 1; };
    row.choose = [](Config &c, int index) { c.*Member = index == 0; };
    return row;
}

template <auto Member>
Row Number(const char *key, const char *label, const char *help, const std::vector<double> &values,
           double display_scale = 1.0, const char *suffix = "", double original = -1.0) {
    Row row{.key = key, .label = label, .help = help};
    const double top = values.empty() ? 0.0 : values.back();
    row.value = [display_scale, suffix, original, top](const Config &c) {
        const double n = c.*Member;
        if (n == 0 && std::string_view(suffix) == " FPS") {
            return std::string("Unlimited");
        }
        std::string text = std::format("{:.3g}{}", n * display_scale, suffix);
        // 0.0.0.28: the original game's value and the highest preset are named.
        if (original >= 0.0 && std::abs(n - original) < 0.00001) {
            text += " (Original)";
        } else if (original >= 0.0 && std::abs(n - top) < 0.00001) {
            text += " (Ultimate)";
        }
        return text;
    };
    row.step = [values](Config &c, int direction) {
        // Preserve a hand-edited value until this row is changed. Move to the next preset,
        // rather than rounding first and skipping a value on either side of it.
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
    if (values.size() >= 2 && values.size() <= 3) {
        for (double n : values) {
            row.choices.push_back(std::format("{:.3g}{}", n * display_scale, suffix));
        }
        row.choice = [values](const Config &c) {
            for (std::size_t i = 0; i < values.size(); ++i) {
                if (std::abs(c.*Member - values[i]) < 0.00001) {
                    return static_cast<int>(i);
                }
            }
            return -1;
        };
        row.choose = [values](Config &c, int index) { c.*Member = values.at(index); };
    }
    return row;
}

Row Resolution() {
    Row row{.key = "video.width", .label = "Resolution", .help = "Window size. Fullscreen uses the desktop.\nCommand-line --window overrides this setting."};
    row.value = [](const Config &c) {
        if (c.window_width == 0 && c.window_height == 0) {
            return std::string("Desktop");
        }
        return std::format("{} x {}", c.window_width, c.window_height);
    };
    row.step = [](Config &c, int direction) {
        auto       sizes = ResolutionList(g_sizes, c.window_width, c.window_height);
        const auto it = std::ranges::find_if(sizes, [&](auto s) {
            return s.width == c.window_width && s.height == c.window_height;
        });
        const int  index = it == sizes.end() ? 0 : static_cast<int>(it - sizes.begin());
        auto       next = sizes[(index + direction + sizes.size()) % sizes.size()];
        c.window_width = next.width;
        c.window_height = next.height;
    };
    return row;
}

/**
 * Names a binding action for the settings pages.
 */
std::string ActionLabel(std::string_view action) {
    static constexpr std::pair<std::string_view, const char *> names[] = {
        {"cross",           "Cross"          },
        {"circle",          "Circle"         },
        {"square",          "Square"         },
        {"triangle",        "Triangle"       },
        {"up",              "D-pad Up"       },
        {"down",            "D-pad Down"     },
        {"left",            "D-pad Left"     },
        {"right",           "D-pad Right"    },
        {"start",           "Start"          },
        {"select",          "Select"         },
        {"l1",              "L1"             },
        {"r1",              "R1"             },
        {"l2",              "L2"             },
        {"r2",              "R2"             },
        {"l3",              "L3"             },
        {"r3",              "R3"             },
        {"lx-",             "Move left"      },
        {"lx+",             "Move right"     },
        {"ly-",             "Move forward"   },
        {"ly+",             "Move back"      },
        {"rx-",             "Look left"      },
        {"rx+",             "Look right"     },
        {"ry-",             "Look up"        },
        {"ry+",             "Look down"      },
        {"walk",            "Walk"           },
        {"zoom_reset",      "Zoom reset"     },
        {"fps_toggle",      "Toggle FPS"     },
        {"debug_menu",      "Developer menu" },
        {"mode_debug_menu", "Debug menu (R3)"},
        {"gyro_hold",       "Gyro hold"      },
        {"quick_loadout",   "Quick loadout"  },
    };
    for (auto [name, text] : names) {
        if (action == name) {
            return text;
        }
    }
    return std::string(action);
}

std::vector<Row> Bindings() {
    std::vector<Row> rows;
    for (const auto &info : InputActions()) {
        if (info.whole_axis) {
            continue;
        }
        // These host actions have no game-side consumer in this port, or none from a keyboard.
        if (info.action == "developer_menu" || info.action == "gyro_hold") {
            continue;
        }
        std::string action(info.action);
        rows.push_back({.key = "input.bindings." + action, .label = ActionLabel(action), .help = "Confirm, then press a key or mouse button.\nEscape cancels. Square restores this binding.", .value = [action](const Config &) { return InputBindingLabel(action); }, .step = {}, .action = action});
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
    {.button = "dpup", .playstation = "D-pad Up", .xbox = "D-pad Up", .nintendo = "D-pad Up"},
    {.button = "dpdown", .playstation = "D-pad Down", .xbox = "D-pad Down", .nintendo = "D-pad Down"},
    {.button = "dpleft", .playstation = "D-pad Left", .xbox = "D-pad Left", .nintendo = "D-pad Left"},
    {.button = "dpright", .playstation = "D-pad Right", .xbox = "D-pad Right", .nintendo = "D-pad Right"},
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
 * Builds settings rows for controller buttons and host actions.
 */
std::vector<Row> PadBindings() {
    std::vector<Row> rows;
    for (const auto &info : InputActions()) {
        // The developer menu has no consumer in this port, and zoom reset belongs to the mouse wheel's zoom.
        if (!info.pad || info.action == "developer_menu" || info.action == "zoom_reset") {
            continue;
        }
        std::string action(info.action);
        const auto  value = [action](const Config &config) {
            std::string text;
            for (const std::string &button : InputPadBindingNames(action)) {
                text += (text.empty() ? "" : ", ") + PadButtonName(button, config);
            }
            return text.empty() ? std::string("None") : text;
        };
        rows.push_back({.key = "input.gamepad_bindings." + action, .label = ActionLabel(action), .help = "Confirm, then press a controller button. Escape or\nfive seconds cancels. Square restores this binding.", .value = value, .step = {}, .action = action, .pad = true});
    }
    return rows;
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

} // namespace

std::span<const Page> Pages() {
    static const std::vector<Page> pages{
        {.name = "Display",  .rows = {
                                Choice<&Config::fullscreen>("video.fullscreen", "Window mode", "Applies immediately. Fullscreen uses the desktop.", {"Windowed", "Fullscreen"}),
                                Resolution(),
                                Choice<&Config::present_mode>("video.present_mode", "Present mode", "FIFO prevents tearing. Mailbox keeps the newest frame.\nUnsupported modes fall back to FIFO.", {"FIFO", "Mailbox", "Immediate"}),
                                Number<&Config::max_fps>("video.max_fps", "Frame cap", "Limits display frames, not game speed.", {0, 30, 50, 60, 75, 90, 100, 120, 144, 165, 180, 240, 360}, 1, " FPS"),
                                Choice<&Config::interpolation>("video.interpolation", "Interpolation", "Smooths display frames between game ticks.", {"Off", "On"}),
                                Choice<&Config::aspect>("video.aspect", "Aspect ratio", "Auto fills the window. 4:3 adds black side bars.", {"Auto", "4:3"}),
                                Number<&Config::ui_scale>("video.ui_scale", "UI scale", "Scales menus and HUD. Large values can crop the UI.\nUse Left to reduce the scale if it no longer fits.", {0.5, 0.65, 0.75, 0.85, 1, 1.1, 1.25, 1.5}, 100, "%"),
                                Choice<&Config::font_sharp>("video.text_font", "Text font", "Sharp redraws plain ASCII from lang/font.ttf.\n"
                                                                                            "Put the font in your save folder or beside the game.\n"
                                                                                            "Restart after changing the font file.",
                                                            {"Original", "Sharp"}),
                                Choice<&Config::show_fps>("video.show_fps", "Show FPS", "Shows the display and tick rates in a window.", {"Off", "On"}),
                            }  },
        {.name = "Audio",    .rows = {
                              Number<&Config::master_volume>("audio.master_volume", "Master volume", "Adjusts all sound, including music and movies.", {0, .05, .1, .15, .2, .25, .3, .35, .4, .45, .5, .55, .6, .65, .7, .75, .8, .85, .9, .95, 1}, 100, "%"),
                              Choice<&Config::soundtrack>("audio.soundtrack", "Soundtrack", "Applies when the next song starts; no restart needed.\nCustom needs soundtrack/soundtrack.json recordings.", {"PS2", "Custom"}),
                              Choice<&Config::dualsense_speaker>("audio.dualsense_speaker", "DualSense Speaker", "Plays sound effects on a DualSense controller speaker.\nTurn off if you want to keep vanilla experience", {"Off", "On"}),
                              Number<&Config::controller_volume>("audio.controller_volume", "Controller volume", "DualSense speaker volume, after master volume.", {0, .1, .2, .3, .4, .5, .6, .7, .8, .9, 1, 1.25, 1.5, 1.75, 2}, 100, "%"),
                          }      },
        {.name = "Controls", .rows = {
                                 Number<&Config::mouse_sensitivity>("input.mouse_sensitivity", "Mouse sensitivity", "Camera turn per count of mouse movement.", {.01, .025, .05, .075, .1, .15, .2, .3, .5, .75, 1}),
                                 Choice<&Config::mouse_invert_y>("input.mouse_invert_y", "Invert mouse Y", "Reverses vertical mouse look.", {"Off", "On"}),
                                 Choice<&Config::mouse_capture>("input.mouse_capture", "Capture mouse", "Keeps the pointer inside the game.\nRelease with a configured mouse-release key.", {"Off", "On"}),
                                 Number<&Config::menu_pointer_speed>("input.menu_pointer_speed", "Menu pointer speed", "Menu hand speed while the mouse is captured.\n100% moves it one window pixel per count.", {.5, .75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3, 4}, 100, "%"),
                                 Choice<&Config::menu_pointer_acceleration>("input.menu_pointer_acceleration", "Menu pointer acceleration", "Fast mouse motion moves the menu hand further.\nSlow motion keeps its precision.", {"Off", "On"}),
                                 Number<&Config::stick_sensitivity>("input.stick_sensitivity", "Stick sensitivity", "Scales controller stick response.", {.5, .75, 1, 1.1, 1.2, 1.33, 1.5, 1.75, 2, 2.5, 3}),
                                 Choice<&Config::stick_invert_x>("input.stick_invert_x", "Invert stick X", "Reverses the right stick's horizontal axis.", {"Off", "On"}),
                                 Choice<&Config::stick_invert_y>("input.stick_invert_y", "Invert stick Y", "Reverses the right stick's vertical axis.", {"Off", "On"}),
                                 Choice<&Config::dualsense_haptics>("input.dualsense_haptics", "DualSense haptics", "Plays vibration on a DualSense's HD actuators.\nFull adds quakes and hit, weapon and monster effects.", {"Off", "Vibration", "Full"}),
                                 Number<&Config::haptics_strength>("input.haptics_strength", "Haptics strength", "DualSense actuator strength.", {0, .25, .5, .75, 1, 1.25, 1.5, 1.75, 2}, 100, "%"),
                                 Choice<&Config::glyphs_new>("input.glyphs", "Button symbols", "New redraws the game's button symbols from glyphs/.\nOriginal keeps the PlayStation art.", {"Original", "New"}),
                                 Choice<&Config::glyph_device>("input.glyph_device", "Glyph style", "Auto follows the last device used.\nKeyboard prompts follow your current bindings.", {"Auto", "PS3", "PS4", "PS5", "PS5 Color", "Xbox", "Switch", "Steam Deck", "Steam Controller", "Keyboard"}),
                                 Choice<&Config::keyboard_walk>("input.keyboard_walk", "Keyboard movement", "Run: keys run and the Walk key walks.\nWalk: keys walk and the Walk key runs.", {"Run", "Walk"}),
                                 Choice<&Config::mouse_zoom>("input.mouse_zoom", "Mouse wheel zoom", "Wheel changes camera distance while walking.\nMenus use the wheel for selection instead.", {"Off", "On"}),
                                 Choice<&Config::mouse_fixed_look>("input.mouse_fixed_look", "Fixed camera mouse look", "Gently look around fixed-camera rooms.\nThe view returns when the mouse rests.", {"Off", "On"}),
                             }},
        {.name = "Game",     .rows = {
                             Choice<&Config::autosave>("game.autosave", "Autosave", "Saves on arriving in a town or on a dungeon floor.\nThe load screen lists it first.", {"Off", "On"}),
                             Choice<&Config::quick_loadout_plate>("game.quick_loadout_title", "Quick loadout title", "How the D-pad down panel shows its title:\non a bar, or on a plate like the EXP gauge's.", {"Bar", "Plate"}),
                             Choice<&Config::skip_intro>("game.skip_intro", "Skip intro", "Boots past the Sony text, the copyright notice\nand the Level-5 logo to the title screen.", {"Off", "On"}),
                             Choice<&Config::auto_use_event_item>("game.auto_use_event_item", "Auto-use event items", "An event that asks for one item you carry\nis handed it without the item picker.", {"Off", "On"}),
                             Choice<&Config::floor_info_monsters>("game.floor_info_monsters", "Floor monster list", "Triangle on a floor's info lists its monsters, drops and\ngate key carrier (spoilers). Off is the original game.", {"Off", "On"}),
                             Choice<&Config::rea_mod>("game.rea_mod", "Mod", "Master switch for Rick's REA mod changes (game.rea_*).\nOff restores the original game for all of them.", {"Off", "On"}),
                             Choice<&Config::rea_drops_60s>("game.rea_drops_60s", "Drops last 60 s", "Dropped ABS, coins and items stay on the floor\nfor 60 seconds before they vanish.", {"Off", "On"}),
                             Choice<&Config::rea_minimap_opacity>("game.rea_minimap_opacity", "Minimap opacity", "Fainter minimap backdrop and tiles.", {"Off", "On"}),
                             Choice<&Config::rea_abs_3x>("game.rea_abs_3x", "3x ABS", "Triples every ABS gain.", {"Off", "On"}),
                             Choice<&Config::rea_stack_255>("game.rea_stack_255", "255 stacks", "Stackable items hold up to 255 (applies when item data loads).", {"Off", "On"}),
                             Choice<&Config::rea_base_speed_110>("game.rea_base_speed_110", "1.1x speed", "Whole game at 1.1x (PCSX2 110%); stacks with F4 and turbo.", {"Off", "On"}),
                             Choice<&Config::rea_respawns>("game.rea_respawns", "Respawns", "Dungeon monsters respawn in waves every 30 seconds.", {"Off", "On"}),
                             Choice<&Config::rea_respawn_foreign>("game.rea_respawn_foreign", "Foreign respawns", "Respawns come from other dungeons' monster pools (next floor).", {"Off", "On"}),
                             Choice<&Config::rea_respawn_blue_markers>("game.rea_respawn_blue_markers", "Blue respawn markers", "Respawned monsters are blue on the minimap.", {"Off", "On"}),
                             Choice<&Config::rea_mob_classes>("game.rea_mob_classes", "Mob classes", "Legendary, Epic, Elite, Berserker, Spectral, Cluster and Nesting doll monsters: own colour, label icon, rainbow map dot.", {"Off", "On"}),
                             Choice<&Config::rea_sewer_nowalls>("game.rea_sewer_nowalls", "Sewer no walls", "Removes the invisible walls in the Underground\nWater Channel (restart to apply).", {"Off", "On"}),
                             Choice<&Config::rea_mob_stats_125>("game.rea_mob_stats_125", "Monster stats +25%", "Every monster (bosses too) has 25% more life,\nattack and defence (PS2 mod 0.0.0.6).", {"Off", "On"}),
                             Choice<&Config::rea_damage_rescale>("game.rea_damage_rescale", "Damage rescale", "Your hits deal max(ATK-DEF, ATK*100/(100+DEF)),\nat least 1 (PS2 mod 0.0.0.15).", {"Off", "On"}),
                             Choice<&Config::rea_backstab>("game.rea_backstab", "Backstab", "Hits from behind a monster deal 20% more\n(PS2 mod 0.0.0.15).", {"Off", "On"}),
                             Choice<&Config::rea_no_oneshot>("game.rea_no_oneshot", "No one-shot", "A hit cannot take you from above 1 HP to 0\n(PS2 mod 0.0.0.20).", {"Off", "On"}),
                             Choice<&Config::rea_long_stun>("game.rea_long_stun", "Longer hit recovery", "Longer invincibility after being hit\n(PS2 mod 0.0.0.20).", {"Off", "On"}),
                             Choice<&Config::rea_spawn_daze>("game.rea_spawn_daze", "Spawn daze", "Spawned monsters start dazed for 1 second;\nchest/mimic/split spawns idle 0.5 s instead.", {"Off", "On"}),
                             Choice<&Config::rea_guard_all_block>("game.rea_guard_all_block", "Guard blocks all", "Guarding blocks all damage, status and knockback,\nguard breaks included (PS2 mod 0.0.0.14r/22e).", {"Off", "On"}),
                             Choice<&Config::rea_monster_clip_x3>("game.rea_monster_clip_x3", "Monster range x3", "Monsters see, show and act from 3x as far\n(PS2 mod 0.0.0.20).", {"Off", "On"}),
                             Choice<&Config::rea_monsters_40>("game.rea_monsters_40", "40 monsters", "Floors hold 40 monsters (PS2 mod 0.0.0.20).", {"Off", "On"}),
                             Choice<&Config::rea_minimap_small>("game.rea_minimap_small", "Small minimap", "Smaller dungeon minimap (PS2 mod 0.0.0.22).", {"Off", "On"}),
                             Choice<&Config::rea_map_rotation>("game.rea_map_rotation", "L3 map rotation", "L3 tap in a dungeon cycles the minimap: full / half / quarter\nopacity, the same at 1/3 size, then hidden.", {"Off", "On"}),
                             Choice<&Config::rea_l3_snap>("game.rea_l3_snap", "L3 quick change", "How the stock L3 character change fires\nwith the map rotation on.", {"Hold L3", "Same press", "L1+L3"}),
                             Choice<&Config::rea_camera_collide_all>("game.rea_camera_collide_all", "Camera hits everything", "The camera stops at every wall, doodad,\nplaced part and sewer pipe, at every zoom.", {"Off", "On"}),
                             Choice<&Config::rea_monster_friendly_fire>("game.rea_monster_friendly_fire", "Monster friendly fire", "Monster attacks can hurt other monsters,\nbut never make them turn on each other.", {"Off", "On"}),
                             Choice<&Config::rea_r3_zoom>("game.rea_r3_zoom", "Zoom (R1+R3)", "Hold R1 and press R3 in a dungeon to cycle\nthe camera 1x / 2x / 3x distance. R3 alone\nstill switches character.", {"Off", "On"}),
                             Choice<&Config::rea_jump>("game.rea_jump", "Jump", "Square jumps in a dungeon; R1+Square does a\nbackflip. Running jumps keep their speed.", {"Off", "On"}),
                             Choice<&Config::rea_camera_pitch_85>("game.rea_camera_pitch_85", "Camera pitch 85", "Camera tilts to +/-85 degrees\nwithout recentering (PS2 mod 0.0.0.22).", {"Off", "On"}),
                             Choice<&Config::rea_red_loadbar>("game.rea_red_loadbar", "Red loading bar", "Red loading bar (PS2 mod).", {"Off", "On"}),
                             Choice<&Config::rea_shop_sort>("game.rea_shop_sort", "Shop sort", "Select in shop bag pane sorts inventory (PS2 0.0.0.22c).", {"Off", "On"}),
                             Choice<&Config::rea_purple_orbs>("game.rea_purple_orbs", "Purple orbs", "Purple ABS orbs (PS2 mod 0.0.0.22).", {"Off", "On"}),
                             Choice<&Config::rea_backfloors>("game.rea_backfloors", "Back floors", "A pink ? spot opens a back floor with a Back Floor Key (+10% mob life/attack\nper level). Stamina = timer: 100->0 in 4 min, +10 per kill; at 0, -2% HP/sec (min 1 HP).", {"Off", "On"}),
                             Choice<&Config::rea_backfloor_pit>("game.rea_backfloor_pit", "Back floor pit", "Falling off a floor also enters its back floor\n(same key needed). (Original): Off.", {"Off (Original)", "On"}),
                             OnOff<&Config::rea_roguelike>("game.rea_roguelike", "Roguelike system", "Level-up upgrade picks (Throw Speed, Range, Power, Stealth,\nStack Size, Limit Break, Engineering). Character menu, Triangle/Y: list. OFF: none."),
                             Number<&Config::rea_aggro_scale>("game.rea_aggro_scale", "Monster aggro range", "How far away monsters notice you and come for you.", {1, 1.5, 2, 2.5}, 100, "%", 1),
                             Number<&Config::monster_cap>("game.monster_cap", "Monster cap", "How many monsters a floor holds with More monsters on.\nApplies from the next floor.", {24, 32, 48, 60, 64, 72, 80, 88, 96, 104}, 1, "", 24),
                            Number<&Config::monster_clip_scale>("game.monster_clip_scale", "Monster draw distance", "Multiplies how far away monsters are drawn.", {.5, .75, 1, 1.5, 2, 3, 4}, 100, "%", 1),
                            Choice<&Config::dungeon_fog>("game.dungeon_fog", "Dungeon fog", "Draws the dungeon floors' fog.", {"Off", "On"}),
                            Number<&Config::fog_scale>("game.fog_scale", "Fog distance", "Pushes the dungeon fog further out.", {.5, .75, 1, 1.5, 2, 3, 4}, 100, "%", 1),
                            Number<&Config::map_far_scale>("game.map_far_scale", "Map draw distance", "Multiplies how far away map parts are drawn.", {.5, .75, 1, 1.5, 2, 3, 4}, 100, "%", 1),
                            Choice<&Config::more_monsters>("game.more_monsters", "More monsters", "Floors hold up to Monster cap monsters (24-104) instead of 24,\nand all of them in range show and act. Applies from the next floor.", {"Off", "On"}),
                             Choice<&Config::transformation_stats>("game.transformation_stats", "Transformation stats", "Monster attack grows twice as fast per level.\nMonica's defence is used when it is higher.", {"Off", "On"}),
                             Choice<&Config::transformation_exp>("game.transformation_exp", "Transformation EXP", "Monster badges gain twice the absorption\nwhile Monica is transformed.", {"Off", "On"}),
                             Choice<&Config::shared_badge_exp>("game.shared_badge_exp", "Shared badge EXP", "A quarter of Monica's absorption also goes\nto every other monster badge.", {"Off", "On"}),
                             Choice<&Config::debug_mode>("game.debug_mode", "Debug mode", "Unlocks the developer menu and debug controls.\nThe boot unlock applies from the next start.", {"Off", "On"}),
                         }        },
        {.name = "Keyboard", .rows = Bindings()           },
        {.name = "Gamepad",  .rows = PadBindings()        },
    };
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

int ChoiceCount(const Row &row) {
    return row.choose && row.choice && row.action.empty() ? static_cast<int>(row.choices.size()) : 0;
}

bool ChooseRow(const Row &row, Config &config, int index) {
    if (index < 0 || index >= ChoiceCount(row)) {
        return false;
    }
    const Config before = config;
    row.choose(config, index);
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
    const auto &c = ConfigGet();
    g_sizes = ResolutionList(WindowDisplayModes(), c.window_width, c.window_height);
}

std::string ButtonName(std::string_view action, const Config &config) {
    auto device = config.glyph_device;
    if (!config.glyphs_new) {
        device = ConfigGlyphDevice::Ps3; // the PS2 pad's names, as the game's art shows them
    }
    if (device == ConfigGlyphDevice::Auto) {
        switch (InputActiveGlyphFamily()) {
            case InputGlyphFamily::Keyboard:
                device = ConfigGlyphDevice::Keyboard;
                break;
            case InputGlyphFamily::Xbox:
                device = ConfigGlyphDevice::Xbox;
                break;
            case InputGlyphFamily::Switch:
                device = ConfigGlyphDevice::Switch;
                break;
            case InputGlyphFamily::SteamDeck:
                device = ConfigGlyphDevice::SteamDeck;
                break;
            case InputGlyphFamily::SteamController:
                device = ConfigGlyphDevice::SteamController;
                break;
            default:
                device = ConfigGlyphDevice::Ps4;
                break;
        }
    }
    if (device == ConfigGlyphDevice::Keyboard) {
        const std::string bindings = InputBindingLabel(action);
        return bindings.substr(0, bindings.find(", "));
    }
    // A pad button moved on the controller is named after the button it now sits on.
    const std::string shown = InputPadGlyphAction(action);
    if (!shown.empty()) {
        action = shown;
    }
    const bool xbox = device == ConfigGlyphDevice::Xbox || device == ConfigGlyphDevice::SteamDeck || device == ConfigGlyphDevice::SteamController;
    const bool sw = device == ConfigGlyphDevice::Switch;
    if (action == "cross") {
        return xbox ? "A" : sw ? "B"
                               : "Cross";
    }
    if (action == "circle") {
        return xbox ? "B" : sw ? "A"
                               : "Circle";
    }
    if (action == "square") {
        return xbox ? "X" : sw ? "Y"
                               : "Square";
    }
    if (action == "select") {
        return sw ? "Minus" : xbox                           ? "View"
                          : device == ConfigGlyphDevice::Ps3 ? "Select"
                                                             : "Touchpad";
    }
    if (action == "l1") {
        return xbox ? "LB" : sw ? "L"
                                : "L1";
    }
    if (action == "r1") {
        return xbox ? "RB" : sw ? "R"
                                : "R1";
    }
    return std::string(action);
}

} // namespace options
