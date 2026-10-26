# Dark Cloud 2 PC Port 0.0.0.35a (TEST)

## New
- **Limit Break** (level-up pick, 50 levels): a broken weapon now deals max(1, unbroken damage x 1% x level) instead of a flat 1. Saved with the other picks.
- **Engineering** (level-up pick, 50 levels): when a wear hit would break your weapon, there is a level% chance (cap 50%) that it auto-repairs to full durability ("Engineering: weapon auto-repaired!"). Card text "+1% auto-repair chance"; a repeat pick shows current -> new. Saved.
- **Evolution list in the Character menu**: Triangle / Y opens a list of every pick and its level. Cross / Enter spends a saved "Decide later" point, and the pick screen opens when you are back on the floor. Triangle or Circle closes it.
- **Per-hit damage log**: every hit on the player is written to the session log with the attack row and name, status and hit flags, raw and final damage, whether it was guarded, HP before -> after, and the attacker's monster and mob class. This is for tracking down the "full HP to 1" poison report.
- Level-up screen header reads "Level Up!" / "Choose an upgrade."; no "Next" in the stat lines.
- Title: "Rechronicled" / "PC Edition" are baked into the logo texture and fade with it.
- R1+R3 cycles camera zoom (R3 alone stays the character switch). Square jump / R1+Square backflip (game.rea_jump).
- tools/rea: halfwall2.py and restore_void.py (sewer map tools).

- **UNSTUCK button** on the in-game Options screen, left of PC SETTINGS (Left from PC SETTINGS, or click). It uses the same plate and highlight and has a tooltip. It closes the menu and moves Max to the centre of the nearest room piece, snapped to its floor; in towns it uses the nearest walkable spot.
- **Sewer channel soft-lock fix**: when you face a ledge 30-95 units up (the walkway above the water channel), a Square jump now gets enough height to climb onto it, plus a small forward push if you are standing still.

## Changed
- **Guarding always blocks all damage** (Rick, Oct 24), whether mods are on or off. Before this, a guarded hit could still take you down to 1 HP. Unit test added.
- Back-floor status plate ("Back Floor N  Stamina N"): moved to a slim plate at the top-right edge, clear of the HP numbers, on a 50% more opaque black. The font size is unchanged. A DC1-style floor plate is still planned (R-HUD1).
- The back-floor options help text now explains Stamina: it is the 0.0.0.33 back-floor timer. It runs from 100 to 0 in 4 minutes and each kill adds 10. At 0 you lose 2% HP per second, but never drop below 1 HP. Its behaviour is unchanged.
- The FPS overlay is off by default (applied once to older config files).
- Camera: game.rea_camera_hits_pipes is merged into game.rea_camera_collide_all.
- Removed the stale F7 / L1+R1+Select mentions (the hotkey was already gone).

## Known / deferred to 0.0.0.35b
- Back-floor pit: still opens the floor-select screen. Planned: a direct loading screen with a large room shot, then a drop into a random room with no enemies.
- Options screen buttons SAVE/LOAD STATE (full save states) and MAIN MENU (with confirmation).
- Card-style level-up screen.
- Poison "full HP to 1": retail's chest poison trap (d01) takes 70% of max HP. No monster poison attack uses a ratio damage flag. Under investigation with the new hit log, and no damage cap has been guessed.
- The dataread index cache was skipped this release.
