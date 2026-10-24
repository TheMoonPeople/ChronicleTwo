# REA difficulty port table (PC port 0.0.0.25)

All settings are under `game.*` in config.json, default ON, and gated by the `game.rea_mod` master switch.

| PS2 change (ISO mod) | Value | PC status |
|---|---|---|
| Monster stats +25% (0.0.0.6) | life/attack/defence v = (5v+2)>>2, max 32767, bosses included | Done 23b, `rea_mob_stats_125` |
| Damage rescale (0.0.0.15) | max(ATK-DEF, ceil(ATK*100/(100+DEF))), min 1 | Done 23b, `rea_damage_rescale` |
| Backstab (0.0.0.15) | x1.2 for Max/Monica from the 120 degree rear arc | Done 23b, `rea_backstab` |
| No one-shot (0.0.0.20) | a hit from above 1 HP leaves at least 1 HP | Done 23b, `rea_no_oneshot` |
| Long stun / i-frames (0.0.0.20) | x4 / x15 / x7 (retail x2 / x7 / x3) | Done 23b, `rea_long_stun` |
| Spawn daze (0.0.0.20, Rick 6:38 PM) | 60 frames (1 s) per spawn; chest/mimic/nesting spawns get no stun, a 30-frame idle | Done 23b, `rea_spawn_daze` |
| Guard blocks everything (0.0.0.14r/22e) | no damage, status or knockback; guard-breakers guarded | Done 23b, `rea_guard_all_block` |
| Monster clip x3 (0.0.0.20) | 800 -> 2400, SET_CLIP_DIST x20 -> x60, hysteresis +30 -> +400 | Done 23b, `rea_monster_clip_x3` |
| 40 live monsters (0.0.0.20) | floor cap 40 | Done 23b, `rea_monsters_40` |
| Respawn waves (0.0.0.20) / foreign pools (22e) | wave tuning from 0.0.0.20 | Done 23; 25: foreign pool draws any non-boss kind from every floor of the other dungeons (up to 6 kinds), waves round-robin through it |
| ABS x3 | every ABS gain x3 | Done, `rea_abs_3x` |
| Drops stay 60 s | 3600 ticks | Done, `rea_drops_60s` |
| Stacks to 255 | stack/owned/bar caps 255 | Done, `rea_stack_255` |
| Game speed 1.1x | PCSX2 110%, audio pitch unchanged | Done, `rea_base_speed_110` |
| Smaller minimap (0.0.0.22) | scale 8.0 -> 5.34375, tiles 8 -> 6, halves 4 -> 3 | Done 23b, `rea_minimap_small` |
| Camera pitch +/-85 (0.0.0.22) | no recentre | Done 23b, `rea_camera_pitch_85` |
| Purple ABS orbs (0.0.0.22) | 80/80/80 -> C0/40/FF | Done 23b, `rea_purple_orbs` |
| Red loading bar | fill 255,32,32, track 50,5,5 | Done 23b, `rea_red_loadbar` |
| R3 zoom (0.0.0.17) | 1x/2x/3x | ON HOLD: unbound until Rick approves an R3/L3 remap |
| Mob classes (ROADMAP) | Legendary/Epic/Elite/Berserker/Spectral/Cluster/Nesting doll | Done 25, default ON (`rea_mob_classes`): colour pulse, lock-on icon, rainbow minimap dot |
| Roguelike Attack Power (0.0.0.25) | +5% player damage per level, max 20 (+100%) | New in 0.0.0.25 |
