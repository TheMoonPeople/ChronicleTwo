# Dark Chronicle PC port 0.0.0.32 (REA) - roguelike switch, range, aggro, stealth, back floors part 3

Built from pc-0.0.0.31 (branch rea-0032; backup branch backup/pre-0032-20261025 @55043bff).

## In
- One "Roguelike system" switch (game.rea_roguelike, ON | OFF, default ON). OFF stops the pick menu, the F7
  and L1+R1+Select triggers and every pick effect (all pick scales return 1). There were no older
  per-pick roguelike keys, so there was nothing to migrate.
- Attack Range pick: Monica's magic and Max's normal, machine, grenade and laser guns multiply their damage
  range by 1 + 0.10 x level, so full damage carries further before the falloff begins. At max level
  (20) there is no distance falloff. The existing projectile-life scale (x1 + 0.05 x level) for machine
  gun and grenade/rocket stays as it was.
- Monster aggro range: game.rea_aggro_scale, default 2.5 (250%). Options row "Monster aggro range"
  100% (Original) / 150 / 200 / 250% (Ultimate). Monster-script target distances past 100 units are
  scaled, so a script threshold R now fires at 100 + 2.5 x (R - 100).
- Stealth pick (new, 10 levels): -5% aggro per level, -50% at most, on top of the 250%.
- Back floors (game.rea_backfloors, default on):
  - Entry is still the 200-unit fall from the floor edge (no key needed).
  - Difficulty: monsters come from the deepest listed floor up to depth floors past the floor you left,
    stopping before the boss floor; stat scaling per depth as in 0.0.0.31.
  - Death ledger: when a chain starts the game records Gilda and item stacks. If you die on a back
    floor, you lose floor(n/2) of each stack gained since then and half the Gilda gained. Key items and
    anything you brought in are safe. The ledger is cleared when you leave any other way and is saved in
    pc.rea_backfloor.ledger.
  - Unlocks: each new depth counts as one back floor cleared, per dungeon and across chains (saved as
    pc.rea_backfloor.clears). Every 5 opens the next unopened main floor in that dungeon, never the boss.
  - Rewards: ABS and Gilda earned on back floors are x1.5. Deeper chest table and the jester chest on
    every 2nd depth stay.
  - Exit returns to the origin floor; leaving keeps all loot.

## Defaults
- game.rea_roguelike on, game.rea_aggro_scale 2.5, game.rea_backfloors on.

## Missing / not verified
- Back floors: no pink '?' entry spot, no keys or key chests, no Stamina status, no rare-item weighting,
  no Mimic boss or mimic spawning, no "cleared" mark in the floor select (only opened), and saved free
  re-entry is moot because entry is still free. Weapons/attachments are not halved on death, only items.
- Death loss depends on retail's post-death flow and has not been played.
- Attack Power pick is not wired (ReaMonsterBaseDamage has no caller).
- Normal gun, Monica magic and laser travel are driven by effect scripts and were not lengthened; only
  their damage range was.
- Nothing was play-tested in game.
