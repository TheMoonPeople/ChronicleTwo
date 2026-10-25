# Dark Cloud 2 PC port 0.0.0.26 (TEST)

Built on 0.0.0.25a (branch rea-0026).

## Fixed / new
- **Sewer water pools:** collision overlays from datapacks (rea_packs/sewer_nowalls) now keep the original unclamped
  material values, so water surfaces keep COL_AREA_WATER, water footsteps and ignore masks again. You should sink to the
  pool bed with splashes and spring-water sounds instead of walking on top of the water. Not yet checked in game.
- **L3 minimap rotation** (game.rea_map_rotation, on by default): in a dungeon, tapping L3 cycles through 7 steps, then loops:
  normal size at 100% / 50% / 25% (75% dimmed), 1/3 size at 100% / 50% / 25%, then hidden.
  Select opens the fullscreen map from any step and uses the current opacity (100% while the minimap is hidden).
  Select now switches between the small and fullscreen maps; it no longer turns the map off.
- **Stock L3 (Max/Monica quick change)** is set by game.rea_l3_snap: 0 = hold L3 for 0.3 s (default),
  1 = fires on the same press as the map cycle, 2 = L1+L3. Change it in PC Settings ("L3 quick change") or in config.json.
- **Settings labels:** the "REA " prefix is removed from every label. The game.rea_* keys are unchanged, so saved configs still work.
- **Settings help box:** descriptions now word-wrap, and the font shrinks to fit when needed. There is no more "..." cut-off;
  "Mob classes" lists all 7 classes.

## Rolled to 0.0.0.27
Camera collision; sewer half-walls (880/849); Evolution menu; enemy friendly fire; Steve (charge attack, 4x jump, pickup/throw);
Spectral behavior; lock-on icon font check; RQF Joker rename; data.zip check; parity remainder and invention variations;
back floors; CT-rltest Ninja fix.
