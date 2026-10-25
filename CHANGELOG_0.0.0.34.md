# Dark Cloud 2 PC Port 0.0.0.34 (TEST)

## Added
- **Roguelike: Stack Size pick** (behind `game.rea_roguelike`, ON by default). The first pick adds +25 to every stackable item's stack cap and each later pick adds +10, up to 250 (Lv 1 = 124 for a 99-stack item, Lv 15+ = 250). Unstackable items stay unstackable. The cap is read through one accessor (`ReaStackCap`) at every stack-cap site: bag stacking (userdata CheckStackRemain), menu merge (menusys), shop room (menushop) and the inventory stackable check (inventmn).
- **Pick levels are saved.** Save schema 2 adds the optional `pc.rea_roguelike` block (levels, banked). A schema 1 save migrates as "no picks", and the title screen resets the picks for a new game.
- **Train stash** (150 places, saved as `pc.rea_stash`). Stand at the empty storage seat of the Blackstone train (seat 11: x 40, z -170, a seat no villager is assigned in any car or chapter) and press F8 or L1+R1+Triangle to open a two-pane Bag / Stash menu. LEFT/RIGHT switches pane, UP/DOWN moves, L1/R1 or PgUp/PgDn pages, CROSS/Enter moves the item, CIRCLE/Triangle/F8/Esc closes it. Everything in the main inventory can be stored, weapons included, except key items. Georama parts have their own stock and are not shown. Equipped gear is not in the bag, so it cannot be stored and each character keeps their equipped weapon. Deaths on back floors never touch the stash.

## Changed
- `game.rea_stack_255` now goes through the same accessor instead of being baked into the item table. With the roguelike switch on, the Stack Size pick decides the cap. With it off, `rea_stack_255` still gives 255.

## Not in this build
- Expanded inventory with an "Inventory size" setting, and the roguelike +10 bag slots pick with overflow to the stash. Both slipped: the bag arrays are fixed-size members of the retail save image (static size asserts, raw offsets and the save image layout depend on them), so they need a separate, careful change.
- No NPC model stands at the stash seat. The stash is a menu you open by standing at the seat.
