#pragma once

// REA 0.0.0.24 TEST: roguelike level-up choice menu (rea_roguelike.cpp). Opens on a weapon or badge level-up
// (CBattleCharaInfo::AddAbs) and on demand with F7 or L1+R1+Select. Up/Down (D-pad or arrow keys) move, Cross or
// Enter picks, 1/2 pick directly, Circle or Escape closes without a pick. Each pick is logged and confirmed on screen.

enum class ReaChoice { ThrowSpeed = 0, AttackRange = 1, AttackPower = 2, Stealth = 3, StackSize = 4, Count };

// A level-up happened; the menu opens on the next frame.
void ReaRoguelikeOnLevelUp(const char *source);
// After the pad is read each frame: trigger keys, menu navigation, and swallowing the pad while the menu is open.
void ReaRoguelikePad();
// Inside the frame, after the game's 2D: the menu and the confirmation line.
void ReaRoguelikeDraw();
bool ReaRoguelikeMenuOpen();
// Stack level of a choice (0 = never taken).
int ReaRoguelikeLevel(ReaChoice choice);
// Throw delay factor (1.0 retail, 0.15 at 17 levels) and projectile life factor (1.0 retail, 2.0 at 20 levels).
float ReaRoguelikeThrowDelayScale();
float ReaRoguelikeRangeScale();
// 0.0.0.25 third choice: player damage to monsters (1.0 retail, 2.0 at 20 levels).
float ReaRoguelikeDamageScale();
// 0.0.0.32, game.rea_roguelike (one switch; off = every scale 1.0, no menu, no F7 / L1+R1+Select).
// Attack Range also stretches the retail shot falloff (CMonsterMan::CheckDamage: full damage to range/2, linear to 0
// at range, 0 beyond; Max's gun range 300, Monica's magic 500): x(1 + 0.10 per level), none at all at Lv 20.
constexpr float kReaNoFalloffScale = 1.0e6f;
float ReaRoguelikeFalloffScale();
// Stealth: -5% aggro range per level, 10 levels (x0.5 at max), on top of game.rea_aggro_scale.
float ReaRoguelikeStealthScale();
// Aggro remap for the distance monster scripts read (GET_TARGET_DIST): unchanged up to kReaAggroKeepDistance so
// close-range attack choices keep their retail distances; beyond, the excess is divided by scale, so a script
// threshold R (> 100) now fires at 100 + scale * (R - 100).
constexpr float kReaAggroKeepDistance = 100.0f;
float ReaAggroRemap(float distance, float scale);
// Pure helper for tests: picks a choice, returns the confirmation text ("" if already at max).
const char *ReaRoguelikePick(ReaChoice choice);
void ReaRoguelikeResetForTest();
// 0.0.0.28 "Decide later": the level-up menu's last row banks the point; F7 / L1+R1+Select reopens the menu to spend it.
int  ReaRoguelikeBanked();
void ReaRoguelikeDecideLaterForTest();
bool ReaRoguelikeSpendBankedForTest(ReaChoice choice);

// 0.0.0.23b: level-up choices pause the dungeon through the retail pause (PauseStart/PauseLoop) and cannot be
// dismissed. dng_main asks ReaRoguelikeWantsPause() next to the Start check; PauseLoop draws and reads the menu.
bool ReaRoguelikeWantsPause();
bool ReaRoguelikePauseActive();
void ReaRoguelikePauseDraw();
bool ReaRoguelikePausePad(); // true once the last queued choice is picked (ends the pause)

// 0.0.0.34 Stack Size pick: every stackable item's per-stack cap rises by +25 on the first pick and +10 on each
// further pick, never past kReaStackCeiling; retail caps (bread 10) apply with no picks. Single items stay single.
constexpr int kReaStackCeiling = 250;
int ReaRoguelikeStackBonus();
// The one stack cap accessor: base is the item table's retail stack_num. game.rea_roguelike on: base + pick bonus
// (ceiling 250, never below base). game.rea_roguelike off: game.rea_stack_255 raises it to 255 as before 0.0.0.34.
int ReaStackCap(int base);
// Pure: the cap for a base and a pick level (tests, and ReaStackCap with the live level).
int ReaStackCapFor(int base, int stack_level);

// 0.0.0.34: pick levels and banked points ride in the save (pc.rea_roguelike).
constexpr int kReaChoiceCount = static_cast<int>(ReaChoice::Count);
struct ReaRoguelikeState {
    int levels[kReaChoiceCount] = {};
    int banked = 0;
};
ReaRoguelikeState ReaRoguelikeExport();
void ReaRoguelikeImport(const ReaRoguelikeState &state); // clamps each level to its max
