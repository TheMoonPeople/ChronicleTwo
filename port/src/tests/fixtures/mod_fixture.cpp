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
std::string   running;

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

EXPORT const char *fixture_running() {
    return running.c_str();
}

EXPORT double fixture_told() {
    return told;
}

EXPORT int ct_mod_start(const CtHost *host) {
    if (host->version < CT_MOD_API_VERSION || host->size < sizeof(CtHost)) {
        return 1;
    }
    game = host;
    if (host->on("frame", Frame, nullptr) != 1 ||
        host->on("no such place", Frame, nullptr) != 0 || host->on_first("no such place", Frame, nullptr) != 0) {
        return 2;
    }
    host->add_function("each_frame", EachFrame, nullptr);
    host->add_function("many", Many, nullptr);
    host->add_function("who", Who, nullptr);
    const char *fail = std::getenv("CT_MOD_FIXTURE_FAIL");
    return fail != nullptr && std::string_view(fail) == "1" ? 3 : 0;
}
