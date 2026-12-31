#ifndef CT_MOD_API_H
#define CT_MOD_API_H

/**
 * Stable C interface for native datapack modules. All calls run on the game thread.
 * Append new fields to CtHost and increment CT_MOD_API_VERSION when extending the interface.
 * Modules can probe for new hooks by checking the return value of on.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define CT_MOD_API_VERSION 1
#define CT_MOD_START "ct_mod_start"

/**
 * Tags shared with C modules for the values exchanged with Luau.
 */
enum CtType { // NOLINT(cppcoreguidelines-use-enum-class) C modules use the same constants.
    CT_NIL = 0,
    CT_NUMBER = 1,
    CT_BOOLEAN = 2,
    CT_TEXT = 3,
    CT_FUNCTION = 4
};

/**
 * A single argument or result passed across the module boundary.
 */
typedef struct CtValue {
    int         type;   /**< CtType tag stored as an int regardless of the compiler's enum size. */
    double      number; /**< Number, boolean (0 or 1), or script function handle for call. */
    const char *text;   /**< Null-terminated UTF-8 borrowed for the duration of the receiving call. */
} CtValue;

/**
 * Writes at most capacity results and returns their count, or a negative value on failure.
 * When capacity is positive, results[0] may hold a CT_TEXT error message.
 * Callbacks must return normally without throwing across the C interface.
 */
typedef int (*CtFunction)(void *user, const CtValue *arguments, int count, CtValue *results, int capacity);

/**
 * Host services available from ct_mod_start until the game exits.
 */
typedef struct CtHost {
    unsigned size;    /**< Size of the host table in bytes. */
    unsigned version; /**< Interface version implemented by the game. */

    void (*log)(const char *text);                                                                /**< Writes a message to the script log. */
    int (*on)(const char *hook, CtFunction handler, void *user);                                  /**< Registers a handler in reverse load order, returning zero for unknown hooks. */
    void (*add_function)(const char *name, CtFunction function, void *user);                      /**< Exposes a function to scripts during ct_mod_start. */
    int (*call)(int handle, const CtValue *arguments, int count, CtValue *results, int capacity); /**< Calls a script and returns the result count or a negative error. */
    int (*on_first)(const char *hook, CtFunction handler, void *user);                            /**< Registers a handler ahead of all regular handlers. */
    const char *(*running)(int *place);                                                           /**< Returns the lowercase pack ID and optionally its zero-based load position, or an empty ID and -1. */
    const char *(*note)(const char *name);                                                        /**< Returns a saved value until the next write or load, or null for a missing key. */
    int (*keep)(const char *name, const char *text);                                              /**< Stores up to 1 MiB under a pack-qualified key or removes it for null text, returning zero on failure. */
    const char *(*saved_version)(const char *pack);                                               /**< Returns the saved version, an empty string for an unversioned pack, or null for an absent pack. */
} CtHost;

/**
 * Signature of the exported ct_mod_start function. Zero accepts the pack and any other result disables it.
 */
typedef int (*CtModStart)(const CtHost *host);

#ifdef __cplusplus
}
#endif

#endif
