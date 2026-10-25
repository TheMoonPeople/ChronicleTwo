# Dark Chronicle PC port 0.0.0.31 (REA) - back floors, part 2

Built from pc-0.0.0.30.

## In
- Back floors in every dungeon (boss maps excepted). 0.0.0.30 only allowed the Underground Water Channel.
- Depth plate: "Back Floor N" sits top-centre on screen while you are on a back floor. It uses the retail
  menu font in the floor-list gold, on the menus' dark fill box. It hides while a menu is open or the
  player has no control.
- Depth is saved: the dungeon floor-entry autosave (and quick save on a dungeon floor) stores the chain as
  `pc.rea_backfloor` {depth, origin, stage} in the save JSON. Loading that save resumes at the same depth,
  so the exit still returns to the origin floor. If the save's map doesn't match the stage, the depth is
  dropped. Old saves and saves made off a back floor have no entry.
- Jester chest (roadmap P3): on every 2nd back-floor level (2, 4, 6...), the first ordinary chest the floor
  places becomes a jester (two-item, flag 0x80) chest. Its second item is the previous ordinary chest's roll
  on that floor, or a second copy of its own item. Map/crystal/key boxes, mimics, and chests that already
  hold two items are left alone.
- The run bat's rem line describes this build.

## Defaults
- game.rea_backfloors stays on (one switch covers everything above).

## Missing / not verified
- Back-floor keys and access point, half loot lost on death, and "every 5 floors unlocks a main floor"
  (roadmap P3) are not in. The spec is one line and doesn't say where the key comes from, which loot
  counts, or what "unlock" means for DC2's floor list.
- Not play-tested in game. In particular: the plate's position next to each dungeon's HUD; whether a long
  legitimate drop in another dungeon (any 20+ frame fall of 200+ units) now starts a back floor; and
  loading a back-floor autosave.
