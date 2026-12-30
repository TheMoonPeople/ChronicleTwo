#ifndef CT_MOD_API_H
#define CT_MOD_API_H

/*
 * What the game offers to a native module of a datapack (docs/MODS.md). Plain C, so a module needs neither the game's
 * headers nor its compiler. Everything runs on the game's thread.
 *
 * What is here stays as it is. Something new is added at the end of CtHost and raises the version by one, so a module
 * runs in every game whose version is at least the one it was built with. A new place for on is not a new version: on
 * says whether the game has it.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define CT_MOD_API_VERSION 1

/* The function a module exports. It returns 0 when it is ready; anything else leaves the module out. */
#define CT_MOD_START "ct_mod_start"

enum CtType {
    CT_NIL = 0,
    CT_NUMBER = 1,
    CT_BOOLEAN = 2,
    CT_TEXT = 3, /* UTF-8, valid until the function that received it returns. */
    /*
     * A script function; number is the handle that call takes. The game keeps the function until it ends, so a script
     * hands it over once, not in every frame.
     */
    CT_FUNCTION = 4
};

typedef struct CtValue {
    int         type;
    double      number;
    const char *text;
} CtValue;

/* Returns how many results it wrote, or a negative number after an error, with a text in results[0] if it has one. */
typedef int (*CtFunction)(void *user, const CtValue *arguments, int count, CtValue *results, int capacity);

typedef struct CtHost {
    unsigned size;    /* sizeof(CtHost) in the game that calls. */
    unsigned version; /* CT_MOD_API_VERSION of that game. */

    void (*log)(const char *text);

    /*
     * Calls handler at a named place of the game (docs/MODS.md lists them). The pack that comes last in load_order is
     * asked first, until one takes over by returning a true first result. Returns 0 when this game has no such place.
     */
    int (*on)(const char *hook, CtFunction handler, void *user);

    /* Adds a field to what require("@native/<pack>") returns to scripts. Only while ct_mod_start runs. */
    void (*add_function)(const char *name, CtFunction function, void *user);
    /* Calls a script function. A negative number means it failed; the game has written the reason to the log. */
    int (*call)(int handle, const CtValue *arguments, int count, CtValue *results, int capacity);
    /*
     * The same as on, but before the handlers of all packs that used on. For a module that others build on, which has to
     * prepare something for them.
     */
    int (*on_first)(const char *hook, CtFunction handler, void *user);
    /*
     * Returns the id of the pack whose module or script runs now, in lower case; empty when none does. place may be 0, or
     * gets where the pack stands in load_order, from 0, and -1 for none.
     */
    const char *(*running)(int *place);
    /* Returns what is noted under a name in the player's game, or 0. Valid until the next keep or until a game is loaded. */
    const char *(*note)(const char *name);
    /*
     * Notes a text (UTF-8, at most 1 MB) under a name; the game writes it into every save from then on. No text takes the
     * note away. Begin the name with the pack's, so packs do not meet. Returns 0 when the text cannot be kept.
     */
    int (*keep)(const char *name, const char *text);
} CtHost;

typedef int (*CtModStart)(const CtHost *host);

#ifdef __cplusplus
}
#endif

#endif
