#pragma once

// REA 0.0.0.24 TEST: roguelike level-up choice menu (rea_roguelike.cpp). Opens on a weapon or badge level-up
// (CBattleCharaInfo::AddAbs) and on demand with F7 or L1+R1+Select. Up/Down (D-pad or arrow keys) move, Cross or
// Enter picks, 1/2 pick directly, Circle or Escape closes without a pick. Each pick is logged and confirmed on screen.

enum class ReaChoice { ThrowSpeed = 0, AttackRange = 1, AttackPower = 2, Count };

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
