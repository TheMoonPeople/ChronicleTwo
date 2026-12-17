#pragma once

#include <string>
#include <string_view>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#include "log/log_config.hpp"
#include "platform/settings.hpp"

// Native gameplay always runs at the NTSC field rate, independently of configuration.
inline constexpr double kConfigTickRateDefault = 60.0;

enum class ConfigAspect {
    Auto,
    FourThree,
};

// input.dualsense_haptics: what a DualSense's actuators play (see dualsense_haptics.hpp).
enum class ConfigHaptics {
    Off,       // Classic rumble only.
    Vibration, // The game's own vibration, played on the actuators.
    Full,      // Also camera quakes and the effects of the player, battles and monsters.
};

// video.render_thread: which thread runs device work. The environment (DC2_RENDER_THREAD, KZ_RENDER_THREAD)
// overrides it, and headless and screenshot runs always use off.
enum class ConfigRenderThread {
    Off,
    Lockstep,
    Async,
};

// video.interpolation's default. On iOS each interpolated display frame costs the render thread a full replay
// through MoltenVK, which cannot keep up in a busy dungeon, so the game presents its logic frames directly by default.
#if defined(__APPLE__) && TARGET_OS_IPHONE
inline constexpr bool kConfigInterpolationDefault = false;
#else
inline constexpr bool kConfigInterpolationDefault = true;
#endif

// game.minimap_position: where the dungeon mini map is drawn. Original leaves it to the game's own map option.
enum class ConfigMinimapPosition {
    Original,
    BottomLeft,
    BottomRight,
};

// game.minimap_size: the side of the corner mini map.
enum class ConfigMinimapSize {
    Small,
    Medium,
    Large,
};

// game.minimap_mode: what the corner mini map shows.
enum class ConfigMinimapMode {
    Follow,    // The floor around the player, north up.
    FullFloor, // The whole floor, still.
};

// game.minimap_icons: the symbols on the corner mini map.
enum class ConfigMinimapIcons {
    Original, // Retail's dots and arrow.
    New,      // An icon for each kind.
};

// game.minimap_frame: the corner mini map's border.
enum class ConfigMinimapFrame {
    None,
    Thin,
    Gold,
};

/** Most extra shots game.spheda_handicap adds to a Spheda hole's par. */
inline constexpr int kSphedaHandicapMax = 5;

struct Config : HostSettings {
    bool               interpolation = kConfigInterpolationDefault;
    ConfigRenderThread render_thread = ConfigRenderThread::Async;
    bool               debug_mode = false;
    bool               autosave = true;
    // game.quick_loadout_title "plate": the quick loadout's title on a plate like the EXP gauge's, not on a bar.
    bool quick_loadout_plate = false;
    // game.skip_intro: boots past the Sony Computer Entertainment text, the copyright notice and the Level-5 logo.
    bool skip_intro = false;
    // game.auto_use_event_item: an event that asks for one item the bag holds is handed it without the item picker.
    bool auto_use_event_item = false;
    // game.spheda_handicap: extra shots, 0 to 5, added to every Spheda hole's par as it is laid out.
    int spheda_handicap = 0;
    // game.floor_info_monsters: Triangle on a dungeon floor's information lists its monsters and their drops.
    bool floor_info_monsters = false;
    // game.minimap_*: the dungeon mini map in a panel in a bottom corner; the other settings apply only there.
    ConfigMinimapPosition minimap_position = ConfigMinimapPosition::Original;
    ConfigMinimapMode     minimap_mode = ConfigMinimapMode::FullFloor;
    ConfigMinimapSize     minimap_size = ConfigMinimapSize::Medium;
    int                   minimap_zoom = 100; /**< Scale of the map in percent, 25 to 400; under 100 a whole floor's panel shrinks with it, over 100 it stays. */
    ConfigMinimapIcons    minimap_icons = ConfigMinimapIcons::New;
    ConfigMinimapFrame    minimap_frame = ConfigMinimapFrame::Gold;
    int                   minimap_background = 50; /**< Opacity of the panel's background, 0 to 100 percent. */
    std::string           minimap_key = "M";       /**< Key that steps through the modes and hides the map; empty for none. */
    // game.more_monsters: a dungeon floor holds up to 60 monsters instead of 24, and all of them in range show and act.
    bool         more_monsters = false;
    bool         transformation_stats = false; /**< Raises badge base attack to at least 33, grows it faster and applies Monica's defence when higher. */
    bool         transformation_exp = false;   /**< Doubles absorption earned by the active transformation badge. */
    bool         shared_badge_exp = false;     /**< Shares a quarter of Monica's absorption with other unlocked badges. */
    ConfigAspect aspect = ConfigAspect::Auto;
    float        ui_scale = 1.0f;
    bool         font_sharp = true;
    bool         mouse_fixed_look = true;
    float        menu_pointer_speed = 1.5f;        /**< Captured menu hand travel per mouse count in window pixels. */
    bool         menu_pointer_acceleration = true; /**< Enables up to twice the menu hand gain for fast captured motion. */
    // video.fov: horizontal field of view of the walking and dungeon cameras at 4:3, in degrees; 0 keeps the
    // game's own (52, or what the area sets). Menus, cutscenes and item pictures keep their projections.
    float fov = 0.0f;
    // video.render_scale: pixels per PS2 line of the 3D render targets; 0 picks the display's height over 480.
    float render_scale = 0.0f;
    // input.camera_distance: the walking camera's distance as a multiple of the area's own.
    float camera_distance = 1.0f;
    // audio.dualsense_speaker: the Ridepod's lines, the treasure chests' opening and the menus' effects
    // play on a DualSense speaker when one is found instead of the TV.
    bool dualsense_speaker = true;
    // audio.controller_volume: gain on the controller speaker, on top of the master volume.
    float         controller_volume = 1.0f;
    ConfigHaptics dualsense_haptics = ConfigHaptics::Full;
    // input.haptics_strength: gain on the DualSense actuators.
    float haptics_strength = 1.0f;
    // log.*: the logger's level, file, retention, console and per-category levels (docs/LOGGING.md).
    LogConfig log;

    bool operator==(const Config &) const = default;
};

// <save root>/../config.json. A missing file is written with the defaults. A file that exists but cannot
// be read leaves the defaults in memory and is never written this session. Returns whether it was read.
bool ConfigLoad();
bool ConfigSave();
bool ConfigSaved();
// Applies and saves both the host settings and the game's presentation fields.
bool ConfigChange(const Config &config);

// Called by SettingsChange once a changed value is stored, with the settings before and after it.
using ConfigChangeHook = void (*)(const HostSettings &before, const HostSettings &after);
void ConfigSetChangeHook(ConfigChangeHook hook);

const Config &ConfigGet();

// Unknown keys and values of the wrong type or range keep their defaults and are logged as warnings.
Config      ConfigParse(std::string_view text);
std::string ConfigSerialize(const Config &config);
