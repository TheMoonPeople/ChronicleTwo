# REA standing rules for Dark Cloud mods

## Version numbering (Rick, 2026-10-24 3:21 PM ET)
Every distinct set of changes gets the next number in the mod sequence (0.0.0.1-22e continues; first PC build with 22d features is 0.0.0.23), with a short changelog, git tag and TEST shortcut.

## Two-lane rule (Rick, 2026-10-24 4:58 PM ET)
Every DC1 and DC2 mod project has two routes: ISO route (patched disc image from decomp/RE, played in PCSX2) and PC port route (standalone native port). Each mod ships on one lane or both as makes sense. Applies from DC1 0.0.0.2 onward.


## Lane-labeling rule (Rick, 2026-10-24 4:59 PM ET)
Whenever discussing anything about the Dark Cloud mods (DC1 or DC2), always state explicitly whether it refers to the PS2 ISO mod or the PC port.



## Simultaneous-lane rule (Rick, Oct 24 2026 5:11 PM ET)
Every rule or change request Rick gives is executed in BOTH lanes at the same time: the current PS2 ISO mod version and the current PC port version, each in its own version track/number. Applies going forward; does not retroactively change in-progress jobs unless Rick says so.


## No-delay rule (Rick, Oct 24 2026 5:12 PM ET)
Don't hold an idea back because the PS2 side is behind. Each achievable idea goes into the soonest version where it can be made to work and tested, in BOTH lanes at once: the PS2 ISO mod (next 22f, 22g...) and the PC port (0.0.0.23 integration, 0.0.0.24 roguelike test, next 0.0.0.25+). If an idea can't be done in a lane, set it aside or drop it for that lane rather than scheduling it far out.

## Numbering rule: letters are fixes only (Rick, Oct 24 2026 5:23 PM ET)
Letter suffixes (22e, 22f, 23b) are ONLY for fixes to that version: small patches, bug fixes, corrections. New systems or big changes get a new whole number. The PS2 ISO mod and the PC port are separate number tracks; always say which lane.

## Roadmap summary (Rick, Oct 24 2026 5:23 PM ET)
- PC port: 0.0.0.23 integration (in progress); 0.0.0.23b fixes (guard, camera collision, sewer d01 walls behind a game.rea_* setting); 0.0.0.24 roguelike test; 0.0.0.25 new gameplay systems (walls, L2/L3, foreign respawns + blue markers, combat, mob classes, movement, loot, shop, chests, regen, sprint, speed, guard decay, photo ideas, clowns); 0.0.0.26 visuals + big systems (AA/bloom, SSAO/shadows, HD textures, lights, HD audience, taming/Mercenary, floors, Mimic boss, stuck teleport, catwalk, town clown test); HD textures/audience that slip become 0.0.0.27.
- PS2 ISO mod: 22e current (being playtested); 22f fixes (sewer walls redone on d01, revert/check the d02 Rainbow Butterfly Wood edits); PS2 ISO mod 0.0.0.23 new systems (town walls, mob classes the disc can do, regen, guard decay, jester chests, photo ideas if the table can be patched, stuck teleport).
- Full plan: FrankenPuter C:\REA\build\ROADMAP_COMPRESSED.md.


## No-wait release rule (Rick, Oct 24 2026 5:25 PM ET)
Do not wait for Rick's approval/go-ahead before starting or releasing DC mod work. Build and release back-to-back in roadmap order (PC port 0.0.0.23 -> 23b -> 0.0.0.25 -> 0.0.0.26; PS2 ISO mod 22f -> PS2 ISO mod 0.0.0.23). Ping Rick when each TEST shortcut is ready. Safety rules still apply.



## PC port only roadmap additions (Rick, Oct 24 2026 5:31 PM ET)
- PC port 0.0.0.25: 300+ new invention variations of existing items (stats, hues, names).
- PC port 0.0.0.27: 100+ new photo targets on existing objects, feeding new items/inventions.
Not planned for the PS2 ISO mod (too difficult there).



## Shortcut location rule (Rick, Oct 24 2026 5:52 PM ET)
TEST shortcuts go ONLY in C:\Users\rickf\Self Actus Studios\. Never create desktop shortcuts.



## Standing rule: Audio standard (Rick, 5:57 PM ET, Oct 24 2026)
Audio standard: the PS2 mod's audio at 1.1x (PCSX2 110% with time-stretch: original pitch, original song tempo, no chipmunk) is the standard for all Dark Cloud builds (DC1 and DC2, PS2 ISO mod and PC port). PC ports keep audio on a separate real-time clock (or pitch-preserving stretch) independent of game speed. No future speed or audio change may regress pitch or song playback speed; the PC port audio regression test must pass before any release.
