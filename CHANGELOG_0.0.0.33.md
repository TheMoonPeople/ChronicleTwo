# Dark Chronicle PC port 0.0.0.33 (REA) - back floors 4, attack power

Built from pc-0.0.0.32 (e8cbadde; branch rea-0033; backup branch backup/pre-0033-20261025 @e8cbadde;
file backups in C:\REA\dc2\modding\backups\pc-pre0033-20261025).

## In
- Back-floor entry spot: a pink "?" floats over a random flat spot (300+ units from where you start) on every
  dungeon floor except boss maps. Stand within 40 units and press confirm. A plate says "Enter the back floor"
  or "A Back Floor Key opens this".
- Back Floor Key (floor-local, used up on entry, never carried to another floor):
  main floor - one chest or one monster (50/50; falls back to the other if a floor has none),
  back floor - the first ordinary chest always holds the next depth's key (a monster if there is no chest).
  "Got a Back Floor Key" shows for 3 s and the top plate shows "Key" while you hold it.
- Free re-entry: a main floor whose back floor you opened once is free from then on; saved in
  pc.rea_backfloor.opened.
- Pit: falling off the floor (old 0.0.0.30 entry) is now optional, game.rea_backfloor_pit (On by default,
  Off (Original)), and needs the same key / opened floor.
- Stamina (back floors only): starts at 100 when a chain starts, empties over 4 minutes, +10 per kill, at 0
  you lose 2% of max HP per second (never below 1 HP from this). Shown on the top plate.
- Rare items: back-floor chests that roll "this rank or better" ask for the table's top rank with
  min(50, 5 x depth)% chance (PickupRandomItem override).
- Mimic boss (depth 10+): a King Mimic of the dungeon is placed. Once it notices you (300 units, or when
  damaged) it rolls 50% every 5 s to spawn a Mimic; every Mimic it makes rolls the same 50% every 5 s to copy
  itself. No spawns while 24 or more monsters are alive.
- Attack Power pick: wired. Every player hit takes its damage from SetDamageParam (melee and every shot); the
  override scales it by 1 + 0.05 x level (x2 at Lv 20; x1 with Roguelike OFF).

## Not in (deferred to 0.0.0.34)
- Attack Range projectile travel for the normal gun, magic and laser: their travel comes from effect scripts,
  not a code range. The machine gun and grenade travel scaling from 0.0.0.31 stays.
- Crystalis tiger: not built. A clone needs a new model/texture file in the run data (the e2xxa variants
  share a base script but carry their own model files), and a texture-pack swap would recolour every
  instance of the base monster.
- Deku Scrub: not started; needs assets extracted from Rick's own OoT copy.
- Stamina is an interpretation (DC1's thirst meter drained hit points; this is a drain timer with HP loss).

## Tests
- 118 tests pass (ReaBackFloor*, SaveJson*, ReaRoguelike*, PcOptions*, *Config*): new RareChance, MimicBoss,
  Stamina, KeyIsUsedUp/OpenedFloors, BackFloorOpenedFloorsRoundTrip.
