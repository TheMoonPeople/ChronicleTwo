#pragma once

// REA mod (PC port) 0.0.0.30, game.rea_backfloors: DC1-style back floors in the Underground Water Channel
// (see backfloor/RESEARCH.md). Falling off the floor (sewer_nowalls removes the guard rails) re-enters the
// same floor id through the dungeon's normal exit path, so the floor is generated anew, one level deeper.
// Each depth level adds 10% monster life and attack, and chests roll from a deeper floor's table.
// Leaving through the floor's exit returns to the floor the chain started on. Escape Powder, death and
// any other mode reset the chain. The depth lives only in memory (not in the save).

struct INIT_LOOP_ARG;

inline constexpr int   kReaBackFloorStage = 0;         // DngSaveDataDungeon->stage_id of the Underground Water Channel.
inline constexpr float kReaBackFloorFallDistance = 200.0f; // How far below the last footing counts as a fall.
inline constexpr float kReaBackFloorFallSpeed = 1.5f;  // Per-frame height change that counts as falling.
inline constexpr int   kReaBackFloorFallFrames = 20;   // Consecutive falling frames needed.
inline constexpr int   kReaBackFloorDepthMax = 99;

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

int  ReaBackFloorDepth();
void ReaBackFloorReset();
// Per frame (mainloop, after ReaRespawnTick).
void ReaBackFloorTick();
// A dungeon floor finished loading its monsters.
void ReaBackFloorFloorLoaded();
// Every mode change, before LoopInit: counts a back-floor entry, sends a normal exit back to the origin
// floor and ends the chain outside the dungeon.
void ReaBackFloorBeforeLoopInit(int loop_no, INIT_LOOP_ARG &arg);
// Test seam: state transitions without the game objects.
void ReaBackFloorTestBegin(int stage, int floor);
