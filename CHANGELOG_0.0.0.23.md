# CHANGELOG 0.0.0.23 (PC port, ChronicleTwo, branch rea-0023)

Lane: **PC port** only. This build brings PS2 ISO mod features into the PC port. Every feature is behind a `game.rea_*` setting in config.json; the defaults are listed below.

- Whole-game 1.1x base speed, like PCSX2 at 110% (`game.rea_base_speed_110`, on). It multiplies with F4 and turbo. Movement gets no separate boost.
- Recolored title logo from PS2 ISO mod 0.0.0.16 (`game.rea_logo_colors`, on): "DARK CLOUD 2" with a green meteor and flames, purple lettering, a gold claw and the gold "DEMETARI'S" signature. It ships as a texture datapack in `rea_packs/logo_colors`.
- Max's three recolored outfits from PS2 ISO mod 0.0.0.16 (`game.rea_max_outfit`, 0 off, 1 purple/green (default), 2 blue/red, 3 black/white; takes effect on restart). They ship in `rea_packs/max_outfit_A/B/C`.
- Monster respawn waves on dungeon floors (`game.rea_respawns`, on).
- Respawned monsters come only from other dungeons' pools, as in PS2 ISO mod 22e (`game.rea_respawn_foreign`, on).
- Respawned monsters show blue on the minimap, RGB 20/60/FF (`game.rea_respawn_blue_markers`, on).
- Mob classes from the ROADMAP (`game.rea_mob_classes`, **off** by default): Elite, Legendary, Berserker, Cluster and Nesting doll. Legendary's speed bonus and guaranteed gem are placeholders. Bomber, Rare loot goblin and Spectral are deferred to 0.0.0.31.
- Engine: datapacks can now append extra pack directories (`rea_packs/<name>` next to the exe) after load_order, even when there is no datapacks.json.
- PS2 ISO mod 22e fixes (chest loot, camera floor, guard HP) are not needed in the PC port, because the patches that caused those bugs aren't in it. L2 throw and L3 minimap zoom are planned for 0.0.0.25.
- Verification: full build, ctest (all passed; 3 timeouts under Idle load passed on rerun), headless title screenshot (recolored logo visible) and a headless `--jump dungeon:0:1` run.
