# Dark Cloud 2 PC Port - REA 0.0.0.28

Branched from pc-0.0.0.27a. The French name "Jester Reaper" is unchanged.

## New
- Controllers: press-to-join for a second pad (co-op docs updated).
- Title: "Rechronicled" (larger, gold) and "PC Edition" centred under the logo, below the meteor tail and above PUSH START, so it reads "Demetari's Dark Cloud 2 Rechronicled PC Edition". This is a port-side TitleModeDraw override (port/src/title.cpp), so ps2/src is untouched.
- Max outfit: the vest recolour in max_outfit_C.
- Settings: the Logo colours and Max outfit rows are removed, and both are now always on.
- Settings: values equal to retail show " (Original)". The top value of a numeric REA setting shows " (Ultimate)".
- Settings: LT/L2 and RT/R2 scroll a full page up or down, stopping at the ends. PageUp and PageDown do the same on keyboard. LB/RB still switch tabs, and the help bar shows "L2/R2: Scroll page".

## Defaults (one-time migration)
- Every REA modification now ships on, at Rick's values:
  - More monsters on, cap 104 (retail 24)
  - Monster, fog and map draw distance 400%
  - Transformation stats and EXP on
  - Shared badge EXP stays off
- Keyboard/mouse:
  - Right mouse is sub-weapon (Circle).
  - Middle mouse and F are guard (R1).
  - Space is jump (Cross), and left mouse still confirms.
  - Right-click still cancels in menus.
  - Zoom reset is now unbound by default. You can still rebind it.
- config.json now has game.rea_config_version (28). An older config gets these defaults once, and its saved keyboard binds are reset once. Only the migrated keys are written, and anything you change after that sticks.

## Rolled to 0.0.0.29
- Retail-style scrollbar (drag, track paging, right stick)
- PC SETTINGS as a row in the retail Options list
- Retail choice buttons and help bar
- Max hat/shoe shuffle
- Steve items, Spectral, lock-on font, Ninja fix, parity remainder, back floors
