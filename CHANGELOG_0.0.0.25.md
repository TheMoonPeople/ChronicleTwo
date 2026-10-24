# Dark Cloud 2 PC Port 0.0.0.25 (TEST)

Based on 0.0.0.23b (rea-0023-integration). Includes everything in 0.0.0.23b.

## New
- Roguelike: third level-up choice **Attack Power** (+5% damage per level, 20 levels, up to x2). Press 3 to pick it.
- Mob classes are **on by default** and easy to spot:
  - Each class has its own colour pulse: Legendary orange, Epic magenta (new), Elite gold, Berserker pale rage flash, Spectral cyan (new), Nesting doll violet, Cluster green.
  - Each class has its own icon before the lock-on name: Legendary ★, Epic ◆, Elite ▲, Berserker ※, Spectral ◎, Nesting doll ●, Cluster ■.
  - Class monsters show a rainbow dot on the minimap instead of blue or red.
  - New classes: Epic (3x life, 2x attack, 3x rewards) and Spectral (1.5x life and attack).
- Renamed "RSF Joker" to **Jester Reaper**.
- Rare (foreign) respawns now draw from every non-boss, non-mimic kind on any floor of the other dungeons (up to 6 kinds loaded per floor, memory permitting). Waves cycle through the kinds, so you see variety instead of the same monster over and over.
- Sewer drop rescue: coins, ABS orbs and items that drop into the water channels the wall removal opened no longer fall below the map. A drop that falls under its ground, or runs out of fall time, is put back on the ground where the enemy died (or at your height). Applies everywhere.
- Audio regression test adds F4 2x + turbo. Covered: 1.1x, 1.5x turbo, F4 2x/3x, and movie A/V sync at all speeds.
- docs/REA_DIFFICULTY_TABLE.md: full table of PS2 difficulty changes and PC status.

## Already in (from 23b)
Smaller minimap, red loading bar, purple ABS orbs, camera pitch ±85, roguelike pause/no-dismiss menu.

## Rolled to 0.0.0.26
Camera collision at all zooms, sewer half-walls 880/849, Evolution menu, enemy friendly fire, Steve charge/jump/throw, the rest of the parity list and 300+ invention variations, R3/L3 remap (waiting for approval), Spectral phasing behaviour (colour only for now), sewer water pools: wading depth plus splash and footstep sounds like spring water (the pack only replaces render meshes; the retail collision floor at water level needs COL_AREA_WATER tagging and a lowered bed), back floors (DC1-style, reference: the DC1 PC port code).
