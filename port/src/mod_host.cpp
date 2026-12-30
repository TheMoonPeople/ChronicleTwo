#include "mod_host.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <format>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

#include "crash/crash.hpp"
#include "log/log.hpp"
#include "luau_runtime.hpp"
#include "platform/datapacks.hpp"
#include "platform/paths.hpp"
#include "platform/vfs.hpp"

namespace {

using mod_host::Function;
using mod_host::Hook;

constexpr std::array<std::string_view, static_cast<std::size_t>(Hook::Count)> kHookNames = {
    "frame",
    "hero.lock_button",
    "hero.choose_target",
    "hero.decide",
    "hero.move",
    "hero.think",
    "hero.step",
    "hero.touch",
    "hero.hit",
    "hero.hurt",
    "hero.draw",
    "hero.shadow",
    "hero.effect",
    "hero.change",
    "hero.reload",
    "monster.think",
    "display.draw",
    "display.drawn",
    "camera.move",
    "camera.view",
    "dungeon.reset",
    "place.ready",
    "place.leave",
    "place.part",
    "place.walk",
    "place.draw",
    "game.ready",
    "game.next",
    "input",
    "event.start",
    "item.get",
    "hero.shoot",
    "hero.fall",
    "monster.hit",
    "save.write",
    "save.read",
    "save.new",
};

constexpr std::size_t kMostValues = 5;                           /**< Numbers a hook can tell. */
constexpr std::size_t kMostAnswers = 5;                          /**< Numbers a handler can change. */
constexpr std::size_t kMostNote = std::size_t{1024} * 1024;      /**< Bytes of one note. */
constexpr std::size_t kMostNotes = std::size_t{8} * 1024 * 1024; /**< Bytes of all notes; a save may have 64 MB. */

/**
 * One handler of a hook.
 */
struct Handler {
    CtFunction  function = nullptr; /**< Function of the module. */
    void       *user = nullptr;     /**< Value the module wants back. */
    int         pack = -1;          /**< Whose it is, by place in the load order. */
    int         order = -1;         /**< Those with a higher one are asked first. */
    std::string label;              /**< What a crash report says while it runs. */
    bool        passed = false;     /**< The log has said that another pack took over before it. */
};

constexpr int kFirst = std::numeric_limits<int>::max(); /**< Order of handlers that come before those of all packs. */

using Handlers = std::array<std::vector<Handler>, kHookNames.size()>;

Handlers                                               handlers;
std::unordered_map<std::string, std::vector<Function>> published;            /**< Functions for scripts, by folded pack id. */
std::vector<Function>                                 *publishing = nullptr; /**< Functions of the module that starts. */

std::vector<SDL_SharedObject *> libraries; /**< The modules that run. */

/**
 * A pack that takes part in the running game.
 */
struct Taking {
    std::string id;   /**< Name of its folder, folded, so that it stays the same however the player writes it. */
    std::string name; /**< Name for people. */
};

std::vector<Taking>                          packs;      /**< In load order. */
std::unordered_map<int, int>                 owners;     /**< Packs of script functions, by handle. */
int                                          now = -1;   /**< Pack whose code runs, or -1. */
std::string_view                             label;      /**< What a crash report says about it. */
int                                          firing = 0; /**< Hooks whose handlers are being called. */
std::vector<std::pair<std::size_t, Handler>> added;      /**< Handlers that came while others were called. */

/**
 * Says whose code runs, for as long as it lives.
 */
class Turn {
public:
    Turn(int pack, std::string_view text) : before_pack(now), before_label(label) {
        now = pack;
        label = text;
        CrashContextSet(CrashKey::Mod, label);
    }

    ~Turn() {
        now = before_pack;
        label = before_label;
        CrashContextSet(CrashKey::Mod, label);
    }

    Turn(const Turn &) = delete;
    Turn &operator=(const Turn &) = delete;

private:
    int              before_pack;
    std::string_view before_label;
};

std::string_view NameOf(int pack) { return pack >= 0 ? std::string_view(packs[static_cast<std::size_t>(pack)].name) : "the game"; }

void Insert(std::size_t hook, Handler handler) {
    std::vector<Handler> &list = handlers[hook];
    const auto            place = std::ranges::find_if(list, [&](const Handler &other) { return other.order < handler.order; });
    list.insert(place, std::move(handler));
}

/**
 * Tells once for each handler that was not asked which other pack took over.
 */
void TellPassed(std::span<Handler> list, std::size_t taker, std::string_view hook) {
    const Handler &winner = list[taker];
    for (Handler &other : list.subspan(taker + 1)) {
        if (!other.passed && other.pack != winner.pack && winner.order != kFirst) {
            other.passed = true;
            CT_LOG_WARN(Script, "mod: {} took over {}, so {} was not asked; the pack that comes later in load_order goes first (said once)", NameOf(winner.pack), hook,
                        NameOf(other.pack));
        }
    }
}

/**
 * Returns the file of a pack's module. A name without an extension gets the one of the system the game runs on, so one
 * pack can bring a file for each.
 */
std::filesystem::path ModuleFile(const datapacks::PackInfo &pack) {
#if defined(_WIN32)
    constexpr const char *kExtension = ".dll";
#elif defined(__APPLE__)
    constexpr const char *kExtension = ".dylib";
#else
    constexpr const char *kExtension = ".so";
#endif
    std::filesystem::path file = pack.location / std::filesystem::path(std::u8string(pack.module.begin(), pack.module.end()));
    if (!file.has_extension()) {
        file += kExtension;
    }
    return file;
}

void HostLog(const char *text) {
    CT_LOG_INFO(Script, "mod: {}", text != nullptr ? text : "");
}

int Add(const char *hook, CtFunction function, void *user, int order) {
    const auto found = std::ranges::find(kHookNames, std::string_view(hook != nullptr ? hook : ""));
    if (found == kHookNames.end() || function == nullptr) {
        return 0;
    }
    const auto place = static_cast<std::size_t>(found - kHookNames.begin());
    Handler    handler{.function = function, .user = user, .pack = now, .order = order, .label = std::format("{} at {}", NameOf(now), *found)};
    if (firing > 0) {
        added.emplace_back(place, std::move(handler));
    } else {
        Insert(place, std::move(handler));
    }
    return 1;
}

int HostOn(const char *hook, CtFunction handler, void *user) { return Add(hook, handler, user, now); }

int HostOnFirst(const char *hook, CtFunction handler, void *user) { return Add(hook, handler, user, kFirst); }

const char *HostRunning(int *place) {
    if (place != nullptr) {
        *place = now;
    }
    return now >= 0 ? packs[static_cast<std::size_t>(now)].id.c_str() : "";
}

void HostAddFunction(const char *name, CtFunction function, void *user) {
    if (name != nullptr && function != nullptr && publishing != nullptr) {
        publishing->push_back({name, function, user});
    }
}

int HostCall(int handle, const CtValue *arguments, int count, CtValue *results, int capacity) {
    const auto owner = owners.find(handle);
    const int  pack = owner == owners.end() ? now : owner->second;
    const Turn turn(pack, pack == now ? label : NameOf(pack));
    return luau_runtime::CallFunction(handle, {arguments, static_cast<std::size_t>(std::max(count, 0))},
                                      {results, static_cast<std::size_t>(std::max(capacity, 0))});
}

/**
 * Reports whether a text is UTF-8, which is all that a save can hold.
 */
bool IsText(std::string_view text) {
    const char *at = text.data();
    std::size_t left = text.size();
    while (left > 0) {
        // What is broken reads as U+FFFD, but a text may also hold that one itself.
        const bool replacement = std::string_view(at, left).starts_with("\xEF\xBF\xBD");
        if (SDL_StepUTF8(&at, &left) == SDL_INVALID_UNICODE_CODEPOINT && !replacement) {
            return false;
        }
    }
    return true;
}

const char *HostNote(const char *name) {
    const auto found = mod_host::notes.find(name != nullptr ? name : "");
    return found == mod_host::notes.end() ? nullptr : found->second.c_str();
}

int HostKeep(const char *name, const char *text) {
    const std::string_view key = name != nullptr ? name : "";
    if (key.empty() || !IsText(key)) {
        return 0;
    }
    if (text == nullptr) {
        mod_host::notes.erase(std::string(key));
        return 1;
    }
    const std::string_view value = text;
    std::size_t            all = key.size() + value.size();
    for (const auto &[other, noted] : mod_host::notes) {
        all += other == key ? 0 : other.size() + noted.size();
    }
    if (value.size() > kMostNote || all > kMostNotes || !IsText(value)) {
        CT_LOG_ERROR(Script, "mod: the note {} is too long or no text; not kept", key);
        return 0;
    }
    mod_host::notes.insert_or_assign(std::string(key), std::string(value));
    return 1;
}

constexpr CtHost kHost = {
    .size = sizeof(CtHost),
    .version = CT_MOD_API_VERSION,
    .log = HostLog,
    .on = HostOn,
    .add_function = HostAddFunction,
    .call = HostCall,
    .on_first = HostOnFirst,
    .running = HostRunning,
    .note = HostNote,
    .keep = HostKeep,
};

/**
 * Reports whether a handler gave a number that the game can use.
 */
bool IsNumber(const CtValue &value) {
    return (value.type == CT_NUMBER || value.type == CT_BOOLEAN) && std::isfinite(value.number);
}

/**
 * Loads a pack's module when the player's configuration allows it; false when it does not run.
 */
bool StartModule(const datapacks::PackInfo &pack) {
    if (!pack.module_allowed) {
        CT_LOG_WARN(Script, "mod: {} has program code ({}), which datapacks.json does not allow; left out", pack.name, pack.module);
        return false;
    }
    std::error_code error;
    if (!std::filesystem::is_directory(pack.location, error)) {
        CT_LOG_ERROR(Script, "mod: {} has program code ({}), which only runs from a folder, not from a ZIP archive; left out", pack.name,
                     pack.module);
        return false;
    }
    const std::string file = PathsDisplay(ModuleFile(pack));
    SDL_SharedObject *library = SDL_LoadObject(file.c_str());
    const auto        start = library != nullptr ? std::bit_cast<CtModStart>(SDL_LoadFunction(library, CT_MOD_START)) : nullptr;
    if (start == nullptr) {
        CT_LOG_ERROR(Script, "mod: {}: cannot load {}: {}; left out", pack.name, file, SDL_GetError());
        SDL_UnloadObject(library);
        return false;
    }
    // A module that fails takes back what it asked for.
    Handlers              before = handlers;
    std::vector<Function> functions;
    publishing = &functions;
    const int result = start(&kHost);
    publishing = nullptr;
    if (result != 0) {
        CT_LOG_ERROR(Script, "mod: {}: {} does not start ({}); left out", pack.name, pack.module, result);
        handlers = std::move(before);
        SDL_UnloadObject(library);
        return false;
    }
    // The library stays loaded while the game runs.
    libraries.push_back(library);
    published.insert_or_assign(vfs::FoldKey(pack.id), std::move(functions));
    CT_LOG_INFO(Script, "mod: {} runs {}", pack.name, pack.module);
    return true;
}

} // namespace

namespace mod_host {

Alter alter = nullptr;
Room  room;
Solid solid = nullptr;
Notes notes;

void Start() {
    packs.clear();
    for (const datapacks::PackInfo &pack : datapacks::Enabled()) {
        packs.push_back({.id = vfs::FoldKey(pack.id), .name = pack.name});
    }
    int index = -1;
    for (const datapacks::PackInfo &pack : datapacks::Enabled()) {
        ++index;
        const Turn turn(index, packs[static_cast<std::size_t>(index)].name);
        if (!pack.module.empty() && !StartModule(pack)) {
            continue;
        }
        if (!pack.start.empty() && luau_runtime::RunStartScript(pack.id, pack.start)) {
            CT_LOG_INFO(Script, "mod: {} started {}", pack.name, pack.start);
        }
    }
    Fire(Hook::GameReady);
}

bool Fire(Hook hook, std::span<const float> values, std::span<float> answers) {
    std::vector<Handler> &list = handlers[static_cast<std::size_t>(hook)];
    if (list.empty()) {
        return false;
    }
    std::array<CtValue, kMostValues> given{};
    const std::size_t                count = std::min(values.size(), given.size());
    for (std::size_t index = 0; index < count; ++index) {
        given[index] = {.type = CT_NUMBER, .number = values[index], .text = nullptr};
    }
    const std::size_t asked = std::min({answers.size(), kMostAnswers, count});

    // What a handler adds has its turn from the next time on.
    struct Firing {
        Firing() { ++firing; }

        ~Firing() {
            if (--firing == 0) {
                for (auto &[place, handler] : std::exchange(added, {})) {
                    Insert(place, std::move(handler));
                }
            }
        }
    } const counting;

    for (std::size_t index = 0; index < list.size(); ++index) {
        const Handler                        &handler = list[index];
        const Turn                            turn(handler.pack, handler.label);
        std::array<CtValue, kMostAnswers + 1> results{};
        const int                             written = handler.function(handler.user, given.data(), static_cast<int>(count), results.data(), static_cast<int>(asked + 1));
        for (std::size_t answer = 0; answer < asked; ++answer) {
            if (std::cmp_greater(written, answer + 1) && IsNumber(results[answer + 1])) {
                answers[answer] = static_cast<float>(results[answer + 1].number);
                // What can be answered stands at the end of what is told, and the next handler hears of the change.
                given[count - asked + answer].number = answers[answer];
            }
        }
        if (written > 0 && IsNumber(results[0]) && results[0].number != 0) {
            TellPassed(list, index, kHookNames[static_cast<std::size_t>(hook)]);
            return true;
        }
    }
    return false;
}

std::span<const Function> Functions(std::string_view pack) {
    const auto found = published.find(vfs::FoldKey(pack));
    return found == published.end() ? std::span<const Function>{} : std::span<const Function>(found->second);
}

void As(int pack, const std::function<void()> &work) {
    if (packs.empty()) {
        work();
        return;
    }
    const bool known = std::cmp_less(pack, packs.size()) && pack >= 0;
    const Turn turn(known ? pack : -1, known ? std::string_view(packs[static_cast<std::size_t>(pack)].name) : std::string_view());
    work();
}

void Own(int handle) { owners.insert_or_assign(handle, now); }

void Stop() {
    handlers = {};
    owners.clear();
    packs.clear();
    published.clear();
    alter = nullptr;
    room = {};
    solid = nullptr;
    notes.clear();
    for (SDL_SharedObject *library : libraries) {
        SDL_UnloadObject(library);
    }
    libraries.clear();
}

} // namespace mod_host
