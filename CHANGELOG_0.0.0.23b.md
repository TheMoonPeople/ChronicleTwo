# CHANGELOG 0.0.0.23b (PC port, ChronicleTwo, branch rea-0023b)

Lane: **PC port** only. This is a fix release built on top of 0.0.0.23.

- Removes the invisible walls in the Underground Water Channel (sewer, d01 floors 1 and 9) (`game.rea_sewer_nowalls`, on; takes effect on restart). Steep collision triangles more than 20 units from any visible geometry are dropped, and floors stay. This is the same rule as PS2 ISO mod 22f: 611 triangles on d01f01 and 589 on d01f09, across 107 collision models. It ships as a datapack in `rea_packs/sewer_nowalls` that adds an index list to the converted collision models.
- Guard (HP to 1) and camera floor fixes: not needed in the PC port. Those bugs came from PS2 patches that the PC port doesn't have, and the PC port already has camera ground collision.
- Tools: `tools/rea/classify_sewer_d01.py` and `tools/rea/mkpc_sewer.py` regenerate the pack.
- Audio pitch and tempo fix (PC port): 1.1x base speed, turbo 1.5x and F4 2x/3x no longer raise pitch or speed up songs. Before, at any speed above 1x the device callback rendered speed-times the mixer frames and averaged them down, which gave chipmunk voices and faster music. Playback now stays on wall time at every speed, and only game logic speeds up. FMV audio and pictures both run on wall time, so movies stay in sync, and they were actually out of sync before. In-engine voice lines play at normal speed while the game runs faster. New regression ctest `AudioSpeedPitch.EverySpeedKeepsPitchAndSongTempo`, plus a rule in PORT_PLAN_REA.md: it must pass before any release.
- **Crash fix (0.0.0.23 mid-fight crash, EXCEPTION_ACCESS_VIOLATION reading 0xffffffffffffffff):** after an event rebuilt the dungeon monster stack, the effect manager still held stale monster-level effect bases. The next respawn wave placed a foreign monster whose script loads an effect, `GetBaseChara` read a garbage `base_no`, and `strcmp` ran past `eff_spt_base_def`. Fix: respawns drop stale level-3 effect bases (outside the used dungeon monster stack, or naming no effect row) before placing a monster, and `GetEffSptBaseDefPtr` bounds-checks its index. New ctest `ReaRespawn.EffectBaseOutsideMonsterStackIsStale`.
- PS2 ISO mod difficulty port, each behind a `game.rea_*` setting that defaults on: mob stats 1.25x, damage rescale, no one-shot, spawn daze, monster clip x3, 40 monsters, small minimap, camera pitch +/-85 degrees, red loading bar, purple orbs. New ctest `rea_difficulty_test`.
- R3 zoom: the code is in, but it is **unbound**. Stock R3 stays the character hot-swap until Rick approves a remap.
- Roguelike level-up choice: it now pauses the game and cannot be dismissed (Circle/Escape no longer cancel).

## Spawn daze rework (Rick 6:38 PM)
- Spawn daze is now 60 frames (~1 s, 1/3 of before), applied per spawn, including the floor's own population (this replaces the old 3 s floor-load pause).
- Nesting-doll splits, mimics, chest spawns and other mid-floor spawns the game creates itself get no stun, just a 0.5 s idle (held in place, no contact damage).
- The wave grace timer stays as it was: it only delays when respawn waves start and never froze monsters.

