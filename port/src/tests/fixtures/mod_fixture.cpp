// A native module for mods_test.cpp, built against mod_api.h alone.
#include "mod_api.h"

#include <cstdlib>
#include <string>
#include <string_view>

#ifdef _WIN32
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace {

const CtHost *game = nullptr; /**< Host interface for the current test. */
int           each_frame = 0; /**< Script callback handle. */
int           frames = 0;     /**< Frame callbacks received. */
double        told = 0;       /**< Last script result. */
int           ready = 0;      /**< Startup notifications received. */
int           hits = 0;       /**< Hit callbacks received. */
std::string   running;        /**< Current frame owner and load position. */
std::string   asked;          /**< Touch callback order. */

/**
 * Records frame ownership and invokes the registered script callback.
 */
int Frame(void * /*user*/, const CtValue * /*arguments*/, int /*count*/, CtValue * /*results*/, int /*capacity*/) {
    ++frames;
    int place = -1;
    running = game->running(&place);
    running += ' ' + std::to_string(place);
    if (each_frame != 0) {
        const CtValue number = {.type = CT_NUMBER, .number = static_cast<double>(frames), .text = nullptr};
        CtValue       answer{};
        if (game->call(each_frame, &number, 1, &answer, 1) == 1) {
            told = answer.number;
        }
    }
    return 0;
}

/**
 * Halves the damage of a hit, says that it was guarded and leaves a hit of nothing out.
 */
int Hit(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int capacity) {
    ++hits;
    if (count != 3 || capacity != 3) {
        return 0;
    }
    results[0] = {.type = CT_BOOLEAN, .number = arguments[1].number <= 0 ? 1.0 : 0.0, .text = nullptr};
    results[1] = {.type = CT_NUMBER, .number = arguments[1].number / 2, .text = nullptr};
    results[2] = {.type = CT_BOOLEAN, .number = 1, .text = nullptr};
    return 3;
}

/**
 * Counts game startup notifications or triggers the crash reporting fixture.
 */
int Ready(void * /*user*/, const CtValue * /*arguments*/, int /*count*/, CtValue * /*results*/, int /*capacity*/) {
    if (std::getenv("CT_MOD_FIXTURE_CRASH") != nullptr) {
        std::abort();
    }
    ++ready;
    return 0;
}

/**
 * Raises each number by one.
 */
int Input(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int capacity) {
    if (count != 5 || capacity != 6) {
        return 0;
    }
    results[0] = {.type = CT_NIL, .number = 0, .text = nullptr};
    for (int index = 0; index < count; ++index) {
        results[index + 1] = {.type = CT_NUMBER, .number = arguments[index].number + 1, .text = nullptr};
    }
    return count + 1;
}

/**
 * Leaves out event 13 and item 13.
 */
int Unlucky(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int /*capacity*/) {
    if (count == 0 || arguments[0].number != 13) {
        return 0;
    }
    results[0] = {.type = CT_BOOLEAN, .number = 1, .text = nullptr};
    return 1;
}

/**
 * Notes which of the two handlers of "hero.touch" is asked.
 */
int Touch(void *user, const CtValue * /*arguments*/, int /*count*/, CtValue * /*results*/, int /*capacity*/) {
    asked += user != nullptr ? 'a' : 'b';
    return 0;
}

/**
 * Returns the pack ID visible to the active callback.
 */
int Who(void * /*user*/, const CtValue * /*arguments*/, int /*count*/, CtValue *results, int /*capacity*/) {
    results[0] = {.type = CT_TEXT, .number = 0, .text = game->running(nullptr)};
    return 1;
}

/**
 * Stores the script callback invoked on subsequent frames.
 */
int EachFrame(void * /*user*/, const CtValue *arguments, int count, CtValue * /*results*/, int /*capacity*/) {
    if (count == 1 && arguments[0].type == CT_FUNCTION) {
        each_frame = static_cast<int>(arguments[0].number);
    }
    return 0;
}

/**
 * Returns as many numbers as asked, or an error.
 */
int Many(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int capacity) {
    const int wanted = count > 0 ? static_cast<int>(arguments[0].number) : 0;
    if (wanted > capacity) {
        results[0] = {.type = CT_TEXT, .number = 0, .text = "more than there is room for"};
        return -1;
    }
    for (int index = 0; index < wanted; ++index) {
        results[index] = {.type = CT_NUMBER, .number = static_cast<double>(index + 1), .text = nullptr};
    }
    return wanted;
}

} // namespace

/**
 * Returns the number of frame callbacks.
 */
EXPORT int fixture_frames() {
    return frames;
}

/**
 * Forwards a save update to the host.
 */
EXPORT int fixture_keep(const char *name, const char *text) {
    return game->keep(name, text);
}

/**
 * Reads a note through the host.
 */
EXPORT const char *fixture_note(const char *name) {
    return game->note(name);
}

/**
 * Returns the order of the touch callbacks.
 */
EXPORT const char *fixture_asked() {
    return asked.c_str();
}

/**
 * Returns the ID and load position observed during the last frame.
 */
EXPORT const char *fixture_running() {
    return running.c_str();
}

/**
 * Returns the number of hits seen by the module.
 */
EXPORT int fixture_hits() {
    return hits;
}

/**
 * Returns the number of startup notifications.
 */
EXPORT int fixture_ready() {
    return ready;
}

/**
 * Returns the result of the last script callback.
 */
EXPORT double fixture_told() {
    return told;
}

/**
 * Checks the host interface and registers the fixture hooks and script functions.
 */
EXPORT int ct_mod_start(const CtHost *host) {
    if (host->version < CT_MOD_API_VERSION || host->size < sizeof(CtHost)) {
        return 1;
    }
    game = host;
    if (host->on("frame", Frame, nullptr) != 1 || host->on("hero.hit", Hit, nullptr) != 1 ||
        host->on("game.ready", Ready, nullptr) != 1 || host->on("input", Input, nullptr) != 1 ||
        host->on("event.start", Unlucky, nullptr) != 1 || host->on("item.get", Unlucky, nullptr) != 1 ||
        host->on("hero.touch", Touch, nullptr) != 1 || host->on_first("hero.touch", Touch, &asked) != 1 ||
        host->on("no such place", Frame, nullptr) != 0 || host->on_first("no such place", Frame, nullptr) != 0) {
        return 2;
    }
    host->add_function("each_frame", EachFrame, nullptr);
    host->add_function("many", Many, nullptr);
    host->add_function("who", Who, nullptr);
    const char *fail = std::getenv("CT_MOD_FIXTURE_FAIL");
    return fail != nullptr && std::string_view(fail) == "1" ? 3 : 0;
}
