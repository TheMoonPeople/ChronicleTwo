#pragma once

#include <string>
#include <utility>
#include <vector>

// REA mod (PC port) game.rea_backfloors: DC1-style back floors (see backfloor/RESEARCH.md).
// 0.0.0.30: falling off the floor re-enters the same floor id through the dungeon's normal exit path, so the floor
// is generated anew, one level deeper. Each depth level adds 10% monster life and attack, and chests roll from a
// deeper floor's table. Leaving through the floor's exit returns to the floor the chain started on. Escape Powder,
// death and any other mode reset the chain.
// 0.0.0.31: every dungeon (boss maps excepted), an on-screen depth plate, the depth kept in the floor-entry
// autosave (and restored on load), and a jester (two-item) chest on every 2nd back floor.

// 0.0.0.32: monsters from the table depth floors further on; 1.5x ABS and Gilda on back floors; a death on a back
// floor loses half of what the chain picked up (a ledger: the inventory and Gilda as the chain started, so gear
// brought in and key items are safe); every 5 back floors reached in a dungeon opens its next main-line floor
// (never its last, boss, record). The clear counts and the ledger are kept in pc.rea_backfloor.

struct INIT_LOOP_ARG;
struct ReaBackFloorSave;

inline constexpr int   kReaBackFloorStage = 0;             // Underground Water Channel (the 0.0.0.30 dungeon).
inline constexpr float kReaBackFloorFallDistance = 200.0f; // How far below the last footing counts as a fall.
inline constexpr float kReaBackFloorFallSpeed = 1.5f;      // Per-frame height change that counts as falling.
inline constexpr int   kReaBackFloorFallFrames = 20;       // Consecutive falling frames needed.
inline constexpr int   kReaBackFloorDepthMax = 99;
inline constexpr int   kReaBackFloorJesterEvery = 2;       // Roadmap: jester chest every 2nd back floor.
inline constexpr int   kReaChestTwoItems = 0x80;           // TREASURE_BOX_FLAG_TWO_ITEMS (jester box).
inline constexpr int   kReaChestKindMask = 0x2C0;          // Box look bits (0x40, 0x80, 0x200).
inline constexpr int   kReaChestMimic = 0x100;

inline constexpr int   kReaBackFloorClearsPerUnlock = 5;
inline constexpr float kReaBackFloorRewardScale = 1.5f;
inline constexpr int   kReaBackFloorDungeons = 7;
// 0.0.0.33
inline constexpr int   kReaRareChancePerDepth = 5;     // % per depth that a back-floor chest rolls the table's top rank
inline constexpr int   kReaRareChanceMax = 50;
inline constexpr int   kReaMimicBossDepth = 10;
inline constexpr int   kReaMimicPeriodFrames = 300;    // 5 s at 60 frames
inline constexpr int   kReaMimicLiveCap = 24;
inline constexpr float kReaMimicAggroDistance = 300.0f;
inline constexpr float kReaStaminaMax = 100.0f;
inline constexpr float kReaStaminaFrames = 60.0f * 240.0f; // full to empty in 4 minutes
inline constexpr float kReaStaminaPerKill = 10.0f;
inline constexpr float kReaSpotMinDistance = 300.0f;
inline constexpr float kReaSpotUseDistance = 40.0f;
inline constexpr int   kReaSetupDelayFrames = 30;
using ReaItemCounts = std::vector<std::pair<int, int>>; // (item number, count), sorted by item number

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
// 1.5 on a back floor, else 1 (ABS in CBattleCharaInfo::AddAbs, Gilda in the tick).
float ReaBackFloorRewardScale();
// Death: of each item gained since the chain started, floor(n / 2) is lost; same for Gilda.
ReaItemCounts ReaBackFloorDeathLoss(const ReaItemCounts &start, const ReaItemCounts &now);
int           ReaBackFloorMoneyLoss(int start, int now);
// Whether reaching this many back floors in a dungeon opens a main floor, and which: the first floor record
// without DNG_FLOOR_FLAG_OPEN, never the last record (the boss floor); -1 for none.
bool ReaBackFloorUnlockDue(int clears);
int  ReaBackFloorUnlockTarget(const std::vector<int> &floor_flags);
// Monsters: the table floor depth floors further on, never past last_main.
int  ReaBackFloorMonsterFloor(int floor, int depth, int last_main);
int  ReaBackFloorClears(int stage);
// Save hand-off (memcard.cpp): what pc.rea_backfloor holds, and loading it back.
void ReaBackFloorExport(ReaBackFloorSave &save, bool with_chain);
bool ReaBackFloorHasSaveState(bool with_chain);
void ReaBackFloorImportProgress(const ReaBackFloorSave *save);
void ReaBackFloorRestoreLedger(int money, const ReaItemCounts &items);
// 0.0.0.33
int                 ReaBackFloorRareChance(int depth);
bool                ReaBackFloorMimicBossDue(int depth);
std::pair<int, int> ReaBackFloorMimicIds(int stage); // (Mimic, King Mimic) of a dungeon
float               ReaBackFloorStaminaStep(float stamina);
std::string         ReaBackFloorStatusText(int depth, float stamina, bool key);
bool                ReaBackFloorOpened(int stage, int floor);
void                ReaBackFloorMarkOpened(int stage, int floor);
bool                ReaBackFloorHasKey();
float               ReaBackFloorStamina();
// CTreasureBoxManager::PutTreasureBox, after a chest is stored.
void                ReaBackFloorChestPlaced(int index, int flags, int item0);
void                ReaBackFloorTestGiveKey(bool have);
void                ReaBackFloorTestUseEntry(int stage, int floor);
// Test seams.
void ReaBackFloorTestReached(int stage);
// Test seam: state transitions without the game objects.
void ReaBackFloorTestBegin(int stage, int floor);
