# PC Port 0.0.0.30

## In
- Back floors (DC1-style, from backfloor/RESEARCH.md P0/P1) in the Underground Water Channel (stage 0; the sewer_nowalls pack already removes the guard rails, P2):
  - Falling off the floor (about 200 units below your last footing over 20 falling frames) re-enters the same floor id through the dungeon's normal exit path (NextLoop(LOOP_DUNGEON) + DNG_STATUS_EXIT), so you get a freshly generated layout one back-floor level deeper. The exit's party cure is skipped (DNG_PAUSE_EXIT_HEAL).
  - Each level gives monsters +10% life and attack (on top of the mob classes and +25% stats). Bosses are not affected.
  - Chests on a back floor roll from the chest table `depth` floors further on (capped at the last floor in the table).
  - Taking the floor's exit from a back floor returns you to the floor the chain started on.
  - Escape Powder, death, going to town, or the title screen end the chain. The cap is 99 levels.
- New toggle: PC SETTINGS > Back floors (game.rea_backfloors), with a docs/PC.md row.
- Tests: rea_backfloor_test (fall detection, slopes/jumps/warps ignored, stat/loot scaling, chain counting, exit-to-origin, leave-dungeon reset, retail off). The options key list was updated.

## Defaults
- game.rea_backfloors = true (needs game.rea_mod). No other defaults changed.

## Missing / not verified
- Not playtested. The fall detection assumes +Y is up (it matches ReaDropGroundY). If falling never triggers, this is the first thing to check.
- Depth is not saved: a save or reload on a back floor comes back on the main floor chain at depth 0.
- P3 is not done: back-floor keys, losing half the loot on death, the jester chest, and other dungeons.
- No on-screen depth indicator. It is only in the log ("rea: back floor N").