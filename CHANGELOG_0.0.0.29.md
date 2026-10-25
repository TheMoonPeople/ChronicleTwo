# PC Port 0.0.0.29

## In
- PC SETTINGS menu: retail scroll bar (retail bar0/1/2 sprites via LocalFunc_AdjustScrlBar). Drag it with the mouse, or scroll with the right stick. The fake scroll bar fill is removed.
- The PC SETTINGS entry is a selectable row in the retail Options list: press Up from the top row to focus it, then confirm to open it. It has a blue dashed highlight on hover/focus, and the retail cursor frame is set too.
- Retail-style ON|OFF and 1|2|3 choice buttons for every 2- and 3-value row. Pick with Left/Right + confirm, or click.
- Max hat/shoe shuffle: each run picks a random hat recolour (none/white/green+purple) and shoe recolour (none/green/purple), layered over the outfit pack.
- Lock-on labels: ASCII icons (* + ! x o 8 :) and an ASCII separator when the language is not Japanese, so they no longer show broken glyphs.
- Tests: choice buttons, scroll bar drag mapping, and ASCII icons. The hit test was updated for choice rows.
- Earlier this cycle: Original/Ultimate label tests, the LT/RT page scroll test, and evolution 'Decide later' verified.

## Defaults
- Everything above is always on. There are no new toggles and no existing defaults changed.

## Missing spec (not in 29)
- Steve: cutscene motion IDs for the arm swing and jump, charge time and damage, pickup/throw state hooks, throw damage, and the 4x jump physics hook.
- Spectral: haunt radius, materialise distance, cooldown, and whether it can be hit while invisible.
- Back floors: a spec exists (backfloor/RESEARCH.md R8), but it is not implemented yet.
- Hat shapes (newsboy/other/red cap) need a model swap. Only recolours ship, using approximate texture regions.
- Parity remainder: no list exists.