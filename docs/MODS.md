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

With `on` a module asks to be called at a named place of the game. There is one so far:

| Name | When, and what it tells | Taking over means |
| --- | --- | --- |
| `frame` | A picture is about to be made, in every part of the game, also while it is paused | |

The pack that comes last in `load_order` is asked first, as its files also win over those of the packs before it. A
handler takes over by returning a true first result; the packs before it are not asked, and the log names both once. What
a handler changes is what the next one hears.
A module that others build on can use `on_first`: its handlers come before those of all packs. `running` says which pack
the running code belongs to, and so does a crash report.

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

A module that stays with `mod_api.h` keeps working when the game changes.
