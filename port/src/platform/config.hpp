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
    // REA 0.0.0.35a: the FPS / TICK / DRAWS overlay (video.show_fps) is off by default on every PC build.
    Config() { show_fps = false; }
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
    // game.rea_config_version: 0.0.0.28 one-time migration marker; a file below 28 gets every REA default re-applied once; below 35 gets video.show_fps off once (0.0.0.35a).
    int rea_config_version = 35;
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
    bool rea_mob_classes = true;
    // game.rea_logo_colors: REA mod (PC port): recoloured title logo pack (PS2 ISO mod 0.0.0.16).
    bool rea_logo_colors = true;
    // game.rea_max_outfit: REA mod (PC port): Max outfit recolour pack, 0 off, 1 purple/green, 2 blue/red, 3 black/white.
    int rea_max_outfit = 1;
    // game.rea_sewer_nowalls: REA mod (PC port) 0.0.0.23b: loads rea_packs/sewer_nowalls, the Underground Water Channel (d01f01, d01f09) collision models without invisible walls.
    bool rea_sewer_nowalls = true;
    // game.rea_mob_stats_125: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.6: every monster, bosses included, gets +25% life, attack and defence (v = (5v+2)>>2, max 32767) when placed.
    bool rea_mob_stats_125 = true;
    // game.rea_damage_rescale: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.15: a hit on a monster deals max(ATK-DEF, ceil(ATK*100/(100+DEF))), at least 1, instead of ATK-DEF.
    bool rea_damage_rescale = true;
    // game.rea_backstab: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.15: Max and Monica deal x1.2 damage to a monster hit from within the 120 degree arc behind it.
    bool rea_backstab = true;
    // game.rea_no_oneshot: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.20: a monster hit never takes the player from above 1 HP below 1 (poison and percentage damage are not hits).
    bool rea_no_oneshot = true;
    // game.rea_long_stun: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.20: the invincibility after a hit lasts stun x4 / x15 / x7 instead of x2 / x7 / x3 (guarded, knocked down, staggered).
    bool rea_long_stun = true;
    // game.rea_spawn_daze: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.20: every spawned monster starts stunned for 60 frames (1 s) unless immune; the floor population too; chest/mimic/nesting-doll spawns get no stun, a 30-frame idle.
    bool rea_spawn_daze = true;
    // game.rea_guard_all_block: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.14r / 22e: a guarded hit deals no damage, status or knockback, and guard-breaking attacks are guarded too.
    bool rea_guard_all_block = true;
    // game.rea_monster_clip_x3: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.20: monster clip distance 800 -> 2400, script SET_CLIP_DIST x20 -> x60, view hysteresis +30 -> +400.
    bool rea_monster_clip_x3 = true;
    // game.rea_monsters_40: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.20: a floor keeps up to 40 live monsters (the first population is unchanged).
    bool rea_monsters_40 = true;
    // game.rea_minimap_small: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.22: minimap scale 8.0 -> 5.34375, tiles 8 -> 6, halves 4 -> 3.
    bool rea_minimap_small = true;
    // game.rea_map_rotation: REA mod (PC port) 0.0.0.26: a dungeon L3 tap cycles the minimap through 7 size/opacity steps.
    bool rea_map_rotation = true;
    // game.rea_l3_snap: REA mod (PC port) 0.0.0.26: the stock L3 quick change under the rotation: 0 hold L3, 1 same press, 2 L1+L3.
    int rea_l3_snap = 0;
    // game.rea_camera_collide_all: REA mod (PC port) 0.0.0.27: the camera stops at every wall, doodad and placed part at every zoom (1x too).
    // 0.0.0.35a: also the sewer's overhead pipes and arches (was game.rea_camera_hits_pipes, which is still read and ignored).
    bool rea_camera_collide_all = true;
    // game.rea_monster_friendly_fire: REA mod (PC port) 0.0.0.27a: monster attacks hurt other monsters (retail), but a monster hit by another monster never changes its target.
    bool rea_monster_friendly_fire = true;
    // game.rea_r3_zoom: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.17: R1+R3 in a dungeon cycles 1x / 2x / 3x of the map's camera distance (0.0.0.35a); R3 alone stays the character switch.
    bool rea_r3_zoom = true;
    // game.rea_jump: REA mod PS2 ISO 0.0.0.8+ (0.0.0.25 feel): Square jumps in a dungeon (vy 6.0, launch speed x1.4),
    // R1+Square backflips (5.0 backwards x1.4); a moving landing skips the landing lock. 0.0.0.35a; never ported before.)
    bool rea_jump = true;
    // game.rea_attack_turn: REA mod (PC port) 0.0.0.35b: Dark Cloud 1 style attack steering; the left stick turns Max or
    // Monica (12 degrees per 60 fps tick) during a swing and its recovery. Rotation only; off while locked on.
    bool rea_attack_turn = true;
    // game.rea_camera_pitch_85: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.22: direct camera pitch reaches +/-85 degrees and never recentres.
    bool rea_camera_pitch_85 = true;
    // game.rea_red_loadbar: REA mod (PC port) 0.0.0.23b, PS2 ISO mod: loading bar fill 255,32,32 and track 50,5,5 instead of blue.
    bool rea_red_loadbar = true;
    // game.rea_shop_sort: REA mod (PC port) 0.0.0.36, PS2 ISO mod 0.0.0.22c: Select in the shop bag pane sorts the inventory (MenuSeiton).
    bool rea_shop_sort = true;
    // game.rea_purple_orbs: REA mod (PC port) 0.0.0.23b, PS2 ISO mod 0.0.0.22: ABS orb (CPullItem) colour 80/80/80 -> C0/40/FF.
    bool rea_purple_orbs = true;
    // game.rea_backfloors: REA mod (PC port) 0.0.0.30/31: falling off a dungeon floor (any dungeon since 0.0.0.31, boss maps excepted; depth plate, depth saved, jester chest every 2nd level) enters a regenerated back floor one level deeper (+10% monster life/attack per level, deeper chest rolls); the exit returns to the origin floor.
    bool rea_backfloors = true;
    // game.rea_backfloor_pit: REA mod (PC port) 0.0.0.33: falling off a floor is a second way into its back floor
    // (it needs the same key as the pink "?" spot, or a floor whose back floor is already opened).
    bool rea_backfloor_pit = true;
    // game.rea_roguelike: REA mod (PC port) 0.0.0.32: the one switch for the roguelike system: the level-up pick menu, the Character menu evolution list (Triangle / Y) and every pick's effect (Throw Speed, Attack Range, Attack Power, Stealth, Stack Size, Limit Break, Engineering). Off: none of it.
    bool rea_roguelike = true;
    // game.rea_aggro_scale: REA mod (PC port) 0.0.0.32: monsters' sight/aggro distance multiplier (1.0 retail, 2.5 default). Applied to the distance monster scripts read through GET_TARGET_DIST.
    float rea_aggro_scale = 2.5f;
    // game.more_monsters: a dungeon floor holds up to game.monster_cap monsters instead of 24, and all of them in range show and act.
    bool         more_monsters = true;
    // game.monster_cap: how many monsters a floor holds with more_monsters on (24-104).
    float        monster_cap = 104.0f;
    // game.monster_clip_scale: multiplies monsters' draw distance.
    float        monster_clip_scale = 4.0f;
    // game.dungeon_fog: dungeon floors draw their fog; game.fog_scale pushes the fog's near/far distances out.
    bool         dungeon_fog = true;
    float        fog_scale = 4.0f;
    // game.map_far_scale: multiplies map parts' far clip distance (and the far plane when above 1).
    float        map_far_scale = 4.0f;
    bool         transformation_stats = true; /**< Applies faster badge attack growth and Monica's defence when higher. */
    bool         transformation_exp = true;   /**< Doubles absorption earned by the active transformation badge. */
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
