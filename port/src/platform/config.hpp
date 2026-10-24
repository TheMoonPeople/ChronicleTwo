#pragma once

#include <string>
#include <string_view>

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

struct Config : HostSettings {
    bool               interpolation = true;
    ConfigRenderThread render_thread = ConfigRenderThread::Async;
    bool               debug_mode = false;
    bool               autosave = true;
    // game.turbo_key / game.turbo_pad_button: toggle 1.5x game speed (SDL key name / SDL gamepad button name, empty = none).
    std::string turbo_key = "T";
    std::string turbo_pad_button = "misc1";
    // game.quick_loadout_title "plate": the quick loadout's title on a plate like the EXP gauge's, not on a bar.
    bool quick_loadout_plate = false;
    // game.skip_intro: boots past the Sony Computer Entertainment text, the copyright notice and the Level-5 logo.
    bool skip_intro = false;
    // game.auto_use_event_item: an event that asks for one item the bag holds is handed it without the item picker.
    bool auto_use_event_item = false;
    // game.floor_info_monsters: Triangle on a dungeon floor's information lists its monsters and their drops.
    bool floor_info_monsters = false;
    // game.rea_mod: master switch for every game.rea_* change; off restores retail behaviour for all of them
    bool rea_mod = true;
    // game.rea_drops_60s: dropped ABS, coins and items stay 60 seconds (3600 ticks) before despawning instead of 3-5 seconds
    bool rea_drops_60s = true;
    // game.rea_minimap_opacity: REA mod: minimap backdrop alpha 0x18 and tile alpha 0x20 (retail 0x60/0x80).
    bool rea_minimap_opacity = true;
    // game.rea_abs_3x: REA mod: every ABS gain is multiplied by 3.
    bool rea_abs_3x = true;
    // game.rea_stack_255: REA mod: stackable items' stack, owned and bar caps rise to 255 when the item table loads (never lowered).
    bool rea_stack_255 = true;
    // game.rea_base_speed_110: REA mod (PC port): the whole game runs at 1.1x (PCSX2 110%), stacking with F4 and turbo.
    bool rea_base_speed_110 = true;
    // game.rea_respawns: REA mod (PC port): dungeon floors respawn monsters in waves (PS2 ISO mod 0.0.0.20 tuning).
    bool rea_respawns = true;
    // game.rea_respawn_foreign: REA mod (PC port): respawns come only from other dungeons' pools (PS2 ISO mod 22e).
    bool rea_respawn_foreign = true;
    // game.rea_respawn_blue_markers: REA mod (PC port): respawned monsters show blue (RGB 20/60/FF) on the minimap.
    bool rea_respawn_blue_markers = true;
    // game.rea_mob_classes: REA mod (PC port): Elite, Legendary, Berserker, Cluster and Nesting doll monsters (ROADMAP).
    bool rea_mob_classes = false;
    // game.rea_logo_colors: REA mod (PC port): recoloured title logo pack (PS2 ISO mod 0.0.0.16).
    bool rea_logo_colors = true;
    // game.rea_max_outfit: REA mod (PC port): Max outfit recolour pack, 0 off, 1 purple/green, 2 blue/red, 3 black/white.
    int rea_max_outfit = 1;
    // game.more_monsters: a dungeon floor holds up to game.monster_cap monsters instead of 24, and all of them in range show and act.
    bool         more_monsters = false;
    // game.monster_cap: how many monsters a floor holds with more_monsters on (24-104).
    float        monster_cap = 60.0f;
    // game.monster_clip_scale: multiplies monsters' draw distance.
    float        monster_clip_scale = 1.0f;
    // game.dungeon_fog: dungeon floors draw their fog; game.fog_scale pushes the fog's near/far distances out.
    bool         dungeon_fog = true;
    float        fog_scale = 1.0f;
    // game.map_far_scale: multiplies map parts' far clip distance (and the far plane when above 1).
    float        map_far_scale = 1.0f;
    bool         transformation_stats = false; /**< Applies faster badge attack growth and Monica's defence when higher. */
    bool         transformation_exp = false;   /**< Doubles absorption earned by the active transformation badge. */
    bool         shared_badge_exp = false;     /**< Shares a quarter of Monica's absorption with other unlocked badges. */
    ConfigAspect aspect = ConfigAspect::Auto;
    float        ui_scale = 1.0f;
    bool         font_sharp = false;
    bool         mouse_fixed_look = true;
    float        menu_pointer_speed = 1.5f;        /**< Captured menu hand travel per mouse count in window pixels. */
    bool         menu_pointer_acceleration = true; /**< Enables up to twice the menu hand gain for fast captured motion. */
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
