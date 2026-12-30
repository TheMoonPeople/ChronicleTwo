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

**Program code is not sandboxed and can do anything the player can.** So nothing in a pack can turn it on: the player's
own `datapacks/datapacks.json` has to name the pack.

```json
{
  "schema_version": 1,
  "load_order": ["example"],
  "native": ["example"]
}
```

A module that is not named there, is in a ZIP archive, cannot be loaded or does not start is left out together with the
pack's start script, and the log says why. The rest of the pack stays, and so do the other packs.

## Writing a module

A module needs only [mod_api.h](../port/include/mod_api.h), a plain C interface, so any compiler will do. What is in
there stays; additions raise its version, and a module runs in every game that has at least the version it was built
with. It exports `ct_mod_start`, which the game calls once:

```c
#include "mod_api.h"

static int add(void *user, const CtValue *arguments, int count, CtValue *results, int capacity) {
    if (count < 2 || capacity < 1) {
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
    if (host->version < CT_MOD_API_VERSION) {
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

The pack that comes last in `load_order` is asked first, as its files also win over those of the packs before it. A
handler takes over by returning a true first result; the packs before it are not asked, and the log names both once. What
a handler changes is what the next one hears.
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

A place without handlers costs one comparison. `KZ_NO_DATAPACKS=1` starts the game without any pack.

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

- `heroes` ([heroes.hpp](../port/include/heroes.hpp)): whose turn it is, and the hero beside the one in front.
- `mod_host::alter` ([mod_host.hpp](../port/src/mod_host.hpp)): replaces the corners of flat pictures, or leaves them out.
- `ITEM_COMMON_DATA_MAX` and the two after it ([gamedata.hpp](../port/include/gamedata.hpp)): packs can bring 80 more items, 44 of them
  weapons and 32 that can be used, in `comdat.cfg.json` and the files beside it.
- `mod_host::room`: more textures for a place; `CScene::map_num` can go up to eight maps.
- `mod_host::solid`: adds solid ground to a map, or takes it away.

A module that stays with `mod_api.h` keeps working when the game changes.
