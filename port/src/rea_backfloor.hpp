#pragma once

#include <string>

// REA mod (PC port) game.rea_backfloors: DC1-style back floors (see backfloor/RESEARCH.md).
// 0.0.0.30: falling off the floor re-enters the same floor id through the dungeon's normal exit path, so the floor
// is generated anew, one level deeper. Each depth level adds 10% monster life and attack, and chests roll from a
// deeper floor's table. Leaving through the floor's exit returns to the floor the chain started on. Escape Powder,
// death and any other mode reset the chain.
// 0.0.0.31: every dungeon (boss maps excepted), an on-screen depth plate, the depth kept in the floor-entry
// autosave (and restored on load), and a jester (two-item) chest on every 2nd back floor.

struct INIT_LOOP_ARG;

inline constexpr int   kReaBackFloorStage = 0;             // Underground Water Channel (the 0.0.0.30 dungeon).
inline constexpr float kReaBackFloorFallDistance = 200.0f; // How far below the last footing counts as a fall.
inline constexpr float kReaBackFloorFallSpeed = 1.5f;      // Per-frame height change that counts as falling.
inline constexpr int   kReaBackFloorFallFrames = 20;       // Consecutive falling frames needed.
inline constexpr int   kReaBackFloorDepthMax = 99;
inline constexpr int   kReaBackFloorJesterEvery = 2;       // Roadmap: jester chest every 2nd back floor.
inline constexpr int   kReaChestTwoItems = 0x80;           // TREASURE_BOX_FLAG_TWO_ITEMS (jester box).
inline constexpr int   kReaChestKindMask = 0x2C0;          // Box look bits (0x40, 0x80, 0x200).
inline constexpr int   kReaChestMimic = 0x100;

// Pure fall tracker, fed the player's height once per field frame.
struct ReaFallTracker {
    bool  have = false;
    float ref = 0.0f;
    float prev = 0.0f;
    int   frames = 0;
};
// Returns true on the frame the tracker decides the player fell off the floor.
bool ReaBackFloorFallStep(ReaFallTracker &tracker, float y);

// 100 + 10 per depth level.
int ReaBackFloorStatPercent(int depth);
// The chest table floor to use on a back floor: depth floors further, never past last_floor.
int ReaBackFloorLootFloor(int floor, int depth, int last_floor);
// "Back Floor N" for the depth plate, empty at depth 0.
std::string ReaBackFloorHudText(int depth);
// Whether a chest about to be placed becomes this floor's jester chest. Special boxes (bit 0: map, crystal,
// key, mimic), mimics, boxes already holding two items and empty boxes are left alone.
bool ReaBackFloorWantsJester(int depth, bool already_placed, int flags, int item0);
int  ReaBackFloorJesterFlags(int flags);
// Called by CTreasureBoxManager::PutTreasureBox before a chest is stored.
void ReaBackFloorAdjustChest(int &flags, int item0, int num0, int &item1, int &num1);

int  ReaBackFloorDepth();
int  ReaBackFloorOrigin();
int  ReaBackFloorStage();
void ReaBackFloorReset();
// A loaded save's chain (depth 0 clears it). Kept until the next dungeon mode starts; a different map drops it.
void ReaBackFloorRestore(int depth, int origin, int stage);
// Per frame (mainloop, after ReaRespawnTick).
void ReaBackFloorTick();
// Per frame, after the quick change banner: the depth plate while on a back floor.
void ReaBackFloorDrawHud();
// A dungeon floor finished loading its monsters.
void ReaBackFloorFloorLoaded();
// Every mode change, before LoopInit: counts a back-floor entry, sends a normal exit back to the origin
// floor and ends the chain outside the dungeon.
void ReaBackFloorBeforeLoopInit(int loop_no, INIT_LOOP_ARG &arg);
// Test seam: state transitions without the game objects.
void ReaBackFloorTestBegin(int stage, int floor);
