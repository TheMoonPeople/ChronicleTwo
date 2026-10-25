#pragma once

// REA mod (PC port) 0.0.0.23: dungeon respawns, foreign respawn pools, blue respawn markers and special mob
// classes, ported from the PS2 ISO mod (respawns 0.0.0.20 tuning, 22e foreign pools and blue markers) and the
// ROADMAP mob class specs. Gated by game.rea_respawns, game.rea_respawn_foreign, game.rea_respawn_blue_markers
// and game.rea_mob_classes (all under game.rea_mod). ps2/src stays untouched.

class CActiveMonster;

// Tuning from the PS2 ISO mod 0.0.0.20: one wave every 30 s, at most 80 respawns a floor, 40 live respawn slots,
// 3 s grace after a floor loads, spawn points at least 800 units from the player.
constexpr int   kReaRespawnIntervalTicks = 30 * 60;
constexpr int   kReaRespawnFloorTotal = 80;
constexpr int   kReaRespawnSlotCap = 40;
constexpr int   kReaRespawnGraceTicks = 3 * 60;
constexpr float kReaRespawnMinDistance = 800.0f;
constexpr int   kReaForeignKindsMax = 6;

// Blue respawn marker (PS2 ISO mod 22e: RGB 20/60/FF).
constexpr int kReaRespawnMarkerR = 0x20;
constexpr int kReaRespawnMarkerG = 0x60;
constexpr int kReaRespawnMarkerB = 0xFF;

enum class ReaMobClass { None = 0, Elite, Legendary, Berserker, Cluster, NestingDoll, Epic, Spectral };

// Called at the end of the floor monster load (LoadMonsterFile): resets the floor state and, with
// game.rea_respawn_foreign, loads up to kReaForeignKindsMax monster kinds from other dungeons' pools.
void ReaRespawnFloorLoaded();
// Once a frame from the main loop while a dungeon floor is in control.
void ReaRespawnTick();
// True when the monster came from a respawn (drawn blue on the minimap with game.rea_respawn_blue_markers).
bool ReaRespawnIsRespawned(const CActiveMonster *monster);
bool ReaRespawnBlueMarkers();
// 0.0.0.25: the special class of a live monster (None when it has none).
ReaMobClass ReaRespawnMobClassOf(const CActiveMonster *monster);
// 0.0.0.25: lock-on label text: the class icon (Shift-JIS symbol) and a space before the name, or name unchanged.
char *ReaLockOnName(const CActiveMonster *monster, char *name);

// 0.0.0.25 drop rescue (sewer water channels opened by the wall removal): once a frame, any falling or landed
// pickup (coin, ABS orb, item) that dropped below its fallback ground, or ran out of fall time without finding
// ground, is put back on the ground at its drop point (enemy height, or the player's when lower is invalid).
void ReaPickupRescueTick();

// Pure helpers (unit tested).
// Fallback ground height for a drop: the dropping enemy's height, unless it lies far below the player's feet.
float ReaDropGroundY(float enemy_y, float player_y);
// True when a falling pickup needs rescuing: more than 40 units under its fallback ground, or about to time out.
bool  ReaDropNeedsRescue(float y, float ground_y, int fall_time);
// Number of monsters a wave adds: 0 when the wave is not due or a cap is reached, else up to want.
int         ReaRespawnWaveSize(int ticks_since_load, int ticks_since_wave, int alive, int slot_cap, int floor_total, int want);
// Maps a roll in [0, 1000) to a class: Legendary 1%, Elite 5%, Berserker 4%, Nesting doll 3%, Cluster 4% (respawn waves only),
// Epic 3%, Spectral 4%.
ReaMobClass ReaMobClassForRoll(int roll, bool allow_cluster);
const char *ReaMobClassName(ReaMobClass mob_class);
// Life and attack multipliers in percent for a class.
int ReaMobClassLifePercent(ReaMobClass mob_class);
int ReaMobClassAttackPercent(ReaMobClass mob_class);
// Chance in percent that a nesting doll of generation gen (0 = original) splits again on death: 100, 50, 25, ...
int ReaNestingChancePercent(int gen);
// 0.0.0.25: Shift-JIS icon bytes shown before a class monster's name ("" for None).
const char *ReaMobClassIcon(ReaMobClass mob_class);
// 0.0.0.29: true when the icons are ASCII (any non-Japanese language, or the test override).
bool        ReaAsciiIcons();
bool       &ReaAsciiIconsOverride();
// 0.0.0.25: rainbow minimap colour for class monsters; phase advances one step a frame, returns 0xRRGGBB.
unsigned ReaRainbowRgb(int phase);

// 0.0.0.23b crash fix: an effect base (EFF_SPT_BASE) is only trusted when it lies inside the used part of the
// dungeon monster stack and names a real effect definition row; anything else is a stale entry left by an event
// that rebuilt the monster stack, and must be dropped before a respawn runs a monster script that loads effects.
bool ReaEffectBaseValid(const void *base, int base_no, const unsigned char *stack, int stack_used_qw, int def_count);
// Drops stale level-3 effect bases from FxScriptMan; returns how many were dropped.
int ReaPurgeStaleEffectBases();
