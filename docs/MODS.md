# Start scripts and native modules

Datapacks ([PC.md](PC.md)) replace files and scripts. Two more fields of a pack's `datapack.json` let it take part in
the running game:

```json
{
  "schema_version": 1,
  "name": "Example",
  "start": "mods/example",
  "module": "example"
}
```

- `start` runs the script `scripts/mods/example.luau` of the pack once when the game starts, in load order and in its
  own sandbox.
- `module` loads program code from the pack's folder, before its start script runs: `example.dll` on Windows,
  `example.dylib` on macOS and `example.so` elsewhere, so one pack can bring all three. A name with an extension is
  taken as it is.

**Native modules run with your account’s permissions.** Only enable code you trust. Permission applies to the pack
ID, including future updates installed under that ID. To allow a module, list the pack in both `load_order` and
`native` in your own `datapacks/datapacks.json`.

```json
{
  "schema_version": 1,
  "load_order": ["example"],
  "native": ["example"]
}
```

A pack runs whole or not at all. When its module is not named there, is in a ZIP archive, cannot be loaded or does not
start, or when its start script fails, the game turns off the whole pack, its files included, and every pack that
requires it. The log says why. The other packs stay.

`"api_version": 1` in `datapack.json` says which version of the interface for packs (`CT_MOD_API_VERSION` in
[mod_api.h](../port/include/mod_api.h)) the pack needs. A game with an older one leaves the pack out and says so. The
version covers the start script and the functions of `require("@mod")` as well as modules.

## Scripts and hooks

Use `require("@mod")` in a pack script to register handlers and store save data. The game compiles Luau source
from datapacks and ignores adjacent bytecode caches. Use relative module names after `@lib/` and `@game/`.
A native module exposes its registered functions to scripts from other packs too. Validate every argument and
avoid exposing unrestricted file or process access.

```lua
local mod = require("@mod")

-- Halves all damage to the hero.
mod.on("hero.hit", function(place, damage, guarded)
    return false, damage / 2
end)

mod.on("save.read", function()
    if mod.saved_version() == "1.0" then
        mod.keep("quest", nil)
    end
end)
```

| Function | What it does |
| --- | --- |
| `on(hook, handler)` | Calls the handler at one of the places below, with the same values and results as a module's. Returns `false` when this game has no such place. Only while the start script runs |
| `note(name)` | Returns a text the pack noted in the player's game, or `nil` |
| `keep(name, text)` | Notes a text (UTF-8, at most 1 MB) in the player's game; `nil` takes the note away. Returns `false` when it cannot be kept |
| `saved_version()` | Returns the version the pack had in the loaded save: `""` for none, `nil` when the save does not know the pack |

The game puts the id of the pack before the names of these notes, so packs cannot meet. A module sees them as
`<id>/<name>`, with the id in lower case.

A script function that fails five times in a row is not called again until the next start, and the log says so.

## Writing a module

Build for the game’s platform and architecture using [mod_api.h](../port/include/mod_api.h). Export
`ct_mod_start` with C linkage. Check the interface version and table size before using the host. Register
callbacks once during startup. The game retains script function handles for the session. Text returned by
`host->call` is valid until the next call. Copy it before invoking another script.

```c
#include "mod_api.h"

static int add(void *user, const CtValue *arguments, int count, CtValue *results, int capacity) {
    if (count < 2 || capacity < 1 || arguments[0].type != CT_NUMBER || arguments[1].type != CT_NUMBER) {
        return 0;
    }
    results[0].type = CT_NUMBER;
    results[0].number = arguments[0].number + arguments[1].number;
    return 1;
}

#ifdef _WIN32
__declspec(dllexport)
#endif
int ct_mod_start(const CtHost *host) {
    if (host->version < CT_MOD_API_VERSION || host->size < sizeof(CtHost)) {
        return 1;
    }
    host->add_function("add", add, 0);
    return 0;
}
```

Scripts of this pack and of the packs after it reach those functions by the name of the pack in `load_order`:

```lua
local example = require("@native/example")
print(`{example.add(2, 3)}\n`)
```

With `on` a module asks to be called at a named place of the game:

| Name | When, and what it tells | Taking over means |
| --- | --- | --- |
| `frame` | A picture is about to be made, in every part of the game, also while it is paused | |
| `dungeon.reset` | The dungeon starts or ends; nothing of it may be used any more | |
| `hero.lock_button` | The lock button was pressed | The game does not lock on |
| `hero.choose_target` | Once in each tick, before the game chooses whom the hero turns to | The game does not choose |
| `hero.decide` | The hero is about to read the controls | |
| `hero.move` | The hero has chosen where to go | No enemy blocks the way |
| `hero.think` | The hero has gone there | |
| `hero.step` | The hero has moved. How strong the wind is, and where it blows: x, y, z | |
| `hero.touch` | The game is about to look for a hit on the hero | There is none |
| `hero.hit` | A hit was found. Its place in the list of attacks, its damage, whether the hero guards | The hit does nothing |
| `hero.hurt` | The hero's hits are dealt out, those of monsters come next | |
| `hero.draw`, `hero.effect` | The hero, or their effects, were drawn | |
| `hero.shadow` | The hero's shadow was drawn. Four numbers, the light | |
| `hero.change` | The player asks for the other hero (0) or the one to ride (1) | The game does not change |
| `hero.reload` | A hero's model is about to be replaced: 0 by the menus, 1 by an event | |
| `hero.shoot` | The hero or the Ridepod is about to shoot or to cast. Which hero, which part of them it comes from (below 0 for a charged sword), and how strong a cast is | The game does not shoot |
| `hero.fall` | A hero has no health left, and no powder that helps. Which hero, and 0 for their health. Asked in each tick until they stand or the fall begins | They stay up, with the share of their health in the second result, 0 to 1 |
| `monster.think` | A monster is about to decide. Its slot | It does nothing in this tick |
| `monster.hit` | A hit on a monster was found. Its slot, the hit's place in the list of attacks, its damage, whether the monster guards | The hit does nothing more |
| `display.draw`, `display.drawn` | A part of the display comes next, or is done: 0 for health, items and weapons, 1 for the quick loadout. How far the display is on the screen, 0 to 1 | |
| `camera.move` | The camera is about to follow the hero through the dungeon | It stays where it is |
| `camera.view` | The dungeon or a town is about to be drawn, and the camera has set its view | |
| `place.ready` | The main map of a town or another place outside of dungeons was loaded. Its number | |
| `place.leave` | The maps of a place are about to go | |
| `place.part` | A part of a place is about to be loaded beside its main map. Its number | The module has put it there |
| `place.walk` | Once in each tick in which the hero may walk outdoors. The number of the main map | The game does not look for a border to the next part |
| `place.draw` | A place is being drawn: 0 before what is solid, 1 before what one can see through | |
| `game.ready` | All packs are loaded and their start scripts have run. Nothing of the game is there yet | |
| `game.next` | The game goes to another part. Which one (`LOOP_MODE`), the map or dungeon, the floor, the event; -1 for none | |
| `input` | Once in each tick, before the game looks at the controller. The buttons (`PadButton`), the left stick and the right one, each x and y from 0 to 255 with 128 at rest | |
| `save.new` | The player's game is empty again: when the program starts, and before a new game | |
| `save.read` | A save was loaded, with its notes | |
| `save.write` | The game is about to note how it stands: for a save, or at the start of a floor for a later one | |
| `event.start` | An event is about to run. Its number | It does not run |
| `item.get` | The player is about to get an item. Its number and how many | The game puts nothing in the bag, but goes on as if it had |

Handlers run in reverse load order. Each receives the previous handler’s changes. A true first result stops dispatch
and the log identifies skipped packs once. For notification hooks with an empty last column, the game still performs
its normal action. The host ignores non-finite replacements and values outside the signed integer range after conversion
to single precision.
A module that others build on can use `on_first`: its handlers come before those of all packs. `running` says which pack
the running code belongs to, and so does a crash report.

On `hero.hit` and `monster.hit` a second result changes the damage, and with a third the module decides whether the hit
was guarded. The game then does not lower its damage any more. On `game.next`, `input`, `event.start` and `item.get` the
results after the first replace what the hook tells, in the same order. This module halves all damage to the hero:

```c
static int hit(void *user, const CtValue *arguments, int count, CtValue *results, int capacity) {
    if (count < 2 || capacity < 2) {
        return 0;
    }
    results[0].type = CT_BOOLEAN;
    results[0].number = 0;
    results[1].type = CT_NUMBER;
    results[1].number = arguments[1].number / 2;
    return 2;
}

/* in ct_mod_start: */
host->on("hero.hit", hit, 0);
```

With `keep` a module notes a text in the player's game, and with `note` it reads it. The game writes all notes into its
saves, under `mods`, also those of packs that are not there any more, so nothing is lost when a pack is taken out for a
while. A save without notes looks as it always did, and a game without this part still loads one with them.

A save also holds, under `packs`, the id and version of every pack that changes the game: those with scripts, program
code or gameplay documents, but not those with only pictures, models or sounds. When such a pack is missing or has
another version as the save is loaded, the log says so. `saved_version` tells it to a module, which can bring its old
notes up to date on `save.read`.

A place without handlers costs one comparison.

## Adding items

A document of `menu/cfg7/` in a pack normally replaces the game's whole table. With `"extends": true` it holds only what
the pack adds or changes, and several packs can do so at once:

```json
{
  "schema_version": 2,
  "kind": "item_common",
  "extends": true,
  "records": [
    { "item_no": 2, "max_num": 50 },
    { "item_no": 430, "type": 1, "active_set": 0, "stack_num": 1, "max_num": 300, "icon_texture_no": 0,
      "icon_no": 0, "message_no": 1, "file_name": "wm001", "attribute": 3 }
  ]
}
```

- Every row names its item by `item_no`, also in `wepdat.cfg.json` and `atdat.cfg.json`, whose rows otherwise go by
  their place in the file. A row for an item that is there changes only the members it names; others keep their value. A
  weapon or attachment that is new starts from the values of the last row of the game's table, but it needs a row of its
  own in `wepdat` or `atdat`.
- The game chooses `list_no` itself, and `count` is not needed.
- This works for `comdat`, `wepdat`, `itemdat`, `atdat`, `robodat`, `fishdat`, `grddat` and `comdatmes0` to `comdatmes6`.
- Item numbers go up to 511, and the game uses those up to 428. Saves hold them, so a pack must not change the numbers of
  its items. When two packs name the same item, the one that loads later wins, and the log names both files.
- A document that does not fit is left out alone, and the log says why.

The longer descriptions of items are in the `.mes` files of `meswin/`, which a pack can only replace whole.

## When the game crashes

The crash report names the pack whose code ran, and the place that led to it. The next start leaves out that pack and
those that require it, once, and the notice of the crash says so; the start after it brings them back. Runs without a
player, such as with `--headless`, do not do this. `KZ_NO_DATAPACKS=1` starts the game without any pack.

## The game's own functions

`mod_api.h` stays small on purpose. A module that needs more can call the game's functions and use its variables
directly: on Windows `darkchronicle.exe` offers them by name, all but those that belong to a single source file. The
CMake option `CT_EXPORT_SYMBOLS` turns that off and makes the program 14 MB smaller. On other systems a module has
`mod_api.h` and the places above, and nothing else. Such a module

- is built with this repository's headers, its compiler and its flags, because it shares classes with the game;
- links against an import library made from the program's export table, for example with `llvm-dlltool`;
- fits one build of the game only. Nothing here promises that a function keeps its name, place or meaning, and no change
  to the game has to wait for a mod. The module itself has to check that it runs in the build it was made for, for
  example by the build id in the program's debug directory, and has to return something else than 0 otherwise.

These parts of the game are there for such modules:

- `dc2::dungeon` ([companion.hpp](../port/include/object/dun/companion.hpp)): whose turn it is, and the hero beside the
  one in front.
- `dc2::mods::draw_filter` ([host.hpp](../port/src/mods/host.hpp)): replaces the corners of flat pictures, or leaves them
  out.
- `ITEM_COMMON_DATA_MAX` and those after it ([gamedata.hpp](../port/include/gamedata.hpp)): how many items of each family
  the tables have room for.
- `dc2::mods::texture_room`: more textures for a place; `CScene::map_num` can go up to `kSceneMapMax` maps.
- `options::AddPage` ([rows.hpp](../port/src/options/rows.hpp)): a page of its own in PC SETTINGS, after the game's.
- `dc2::mods::collision_filter`: adds solid ground to a map, or takes it away.

## Compatibility checklist

- Keep the folder or ZIP name stable. Renaming it changes the ID used by dependencies, native permissions and saves.
- Declare required packs and their minimum versions with [`requires`](PC.md). For optional integrations, place
  the provider first and use `pcall(require, "@native/provider")` to handle its absence. There is no automatic
  ordering for optional integrations or manifest field for incompatible packs.
- Test a clean start, an upgrade of an existing save, a missing dependency and both load orders with packs that
  modify the same hooks or items. Keep a backup before removing a pack that adds items.
- Delay irreversible work until `game.ready`. Startup failure removes the pack’s overrides and handlers and
  restores host-managed notes and filters. The host cannot undo arbitrary work performed by native code.
