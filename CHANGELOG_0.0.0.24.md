# 0.0.0.24 - roguelike level-up menu (TEST build)

This is a standalone test build based on c05f2699 (branch rea-rltest). Its only purpose is to prove the roguelike level-up selection works. 0.0.0.23 stays reserved for the first PC build with the 22d features.

- New: a level-up selection menu (port/src/rea_roguelike.cpp), gated by game.rea_mod.
  - Opens on a weapon or monster-badge level-up (AddAbs), on F7, or on the L1+R1+Select controller chord.
  - Up/Down (D-pad or arrows) moves; Cross, Enter or 1/2 picks; Circle, Esc or F7 closes.
  - Each pick shows "PICKED: <choice> Lv N: <effect>" on screen for 5 seconds and writes a "rea roguelike: PICK ..." line to the log.
- Throw Speed: -5% throw delay per level, up to 17 levels (-85%). PLACEHOLDER: the level is tracked and shown, but nothing applies it to the throw timing yet.
- Attack Range: +5% projectile range per level, up to 20 levels (+100%). Real for the Ridepod machine gun and rocket shots (CMachineGun::Set and CRocketLauncher::SetPos lifetimes). Not yet applied to the laser, Max/Monica weapon shots or thrown items.
- Levels last for the session only; they are not saved. Opening the menu does not pause the game.
- Test: tools/input/rea-roguelike-test.input (run with --jump dungeon:0:1 --fast-load --skip-events), plus the ReaRoguelike unit tests.
