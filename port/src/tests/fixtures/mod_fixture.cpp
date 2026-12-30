// A native module for mod_host_test.cpp, built against mod_api.h alone.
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

const CtHost *game = nullptr;
int           each_frame = 0;
int           frames = 0;
double        told = 0;
int           ready = 0;
int           hits = 0;
std::string   running;
std::string   asked;

int Frame(void *, const CtValue *, int, CtValue *, int) {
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

/** Halves the damage of a hit, says that it was guarded and leaves a hit of nothing out. */
int Hit(void *, const CtValue *arguments, int count, CtValue *results, int capacity) {
    ++hits;
    if (count != 3 || capacity != 3) {
        return 0;
    }
    results[0] = {.type = CT_BOOLEAN, .number = arguments[1].number <= 0 ? 1.0 : 0.0, .text = nullptr};
    results[1] = {.type = CT_NUMBER, .number = arguments[1].number / 2, .text = nullptr};
    results[2] = {.type = CT_BOOLEAN, .number = 1, .text = nullptr};
    return 3;
}

int Ready(void *, const CtValue *, int, CtValue *, int) {
    ++ready;
    return 0;
}

/** Raises each number by one. */
int Input(void *, const CtValue *arguments, int count, CtValue *results, int capacity) {
    if (count != 5 || capacity != 6) {
        return 0;
    }
    results[0] = {.type = CT_NIL, .number = 0, .text = nullptr};
    for (int index = 0; index < count; ++index) {
        results[index + 1] = {.type = CT_NUMBER, .number = arguments[index].number + 1, .text = nullptr};
    }
    return count + 1;
}

/** Leaves out event 13 and item 13. */
int Unlucky(void *, const CtValue *arguments, int count, CtValue *results, int) {
    if (count == 0 || arguments[0].number != 13) {
        return 0;
    }
    results[0] = {.type = CT_BOOLEAN, .number = 1, .text = nullptr};
    return 1;
}

/** Notes which of the two handlers of "hero.touch" is asked. */
int Touch(void *user, const CtValue *, int, CtValue *, int) {
    asked += user != nullptr ? 'a' : 'b';
    return 0;
}

int Who(void *, const CtValue *, int, CtValue *results, int) {
    results[0] = {.type = CT_TEXT, .number = 0, .text = game->running(nullptr)};
    return 1;
}

int EachFrame(void *, const CtValue *arguments, int count, CtValue *, int) {
    if (count == 1 && arguments[0].type == CT_FUNCTION) {
        each_frame = static_cast<int>(arguments[0].number);
    }
    return 0;
}

/** Returns as many numbers as asked, or an error. */
int Many(void *, const CtValue *arguments, int count, CtValue *results, int capacity) {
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

EXPORT int fixture_frames() {
    return frames;
}

EXPORT int fixture_keep(const char *name, const char *text) {
    return game->keep(name, text);
}

EXPORT const char *fixture_note(const char *name) {
    return game->note(name);
}

EXPORT const char *fixture_asked() {
    return asked.c_str();
}

EXPORT const char *fixture_running() {
    return running.c_str();
}

EXPORT int fixture_hits() {
    return hits;
}

EXPORT int fixture_ready() {
    return ready;
}

EXPORT double fixture_told() {
    return told;
}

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
