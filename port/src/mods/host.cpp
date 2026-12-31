#include "mods/host.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "assets/data_registry.hpp"
#include "crash/crash.hpp"
#include "log/log.hpp"
#include "luau_runtime.hpp"
#include "platform/datapacks.hpp"
#include "platform/paths.hpp"
#include "platform/vfs.hpp"

namespace dc2::mods {

DrawFilter      draw_filter = nullptr;
TextureRoom     texture_room;
CollisionFilter collision_filter = nullptr;

namespace {

/**
 * Names of the hooks, in the order of Hook.
 */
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

constexpr std::size_t kMaxValues = 5;                                /**< Numbers a hook can tell. */
constexpr std::size_t kMaxAnswers = 5;                               /**< Numbers a handler can change. */
constexpr std::size_t kMaxNoteBytes = std::size_t{1024} * 1024;      /**< Bytes of one note. */
constexpr std::size_t kMaxNotesBytes = std::size_t{8} * 1024 * 1024; /**< Bytes of all notes; a save may have 64 MB. */
constexpr int         kMaxFailures = 5;                              /**< Errors in a row after which a script function rests. */
constexpr int         kFirst = std::numeric_limits<int>::max();      /**< Order of handlers that come before all packs. */

/**
 * One handler of a hook.
 */
struct Handler {
    CtFunction function = nullptr;      /**< Function to call. */
    void      *user = nullptr;          /**< Value the function gets back. */
    int        pack = -1;               /**< Number of the pack it belongs to. */
    int        order = -1;              /**< Handlers with a higher order are asked first. */
    bool       passed_reported = false; /**< Whether the log said that another pack took over before it. */
};

/**
 * Handlers of every hook, in the order they are asked.
 */
using Handlers = std::array<std::vector<Handler>, kHookNames.size()>;

/**
 * A pack that takes part in the running game.
 */
struct RunningPack {
    std::string           id;           /**< Folded id. */
    std::string           name;         /**< Name for people. */
    std::string           version;      /**< Version text, or empty. */
    bool                  saved = true; /**< Whether saves name the pack. */
    bool                  off = false;  /**< Whether the pack failed or needs one that did. */
    std::vector<Function> functions;    /**< Functions its module offers to scripts. */
};

/**
 * A script function that a module or a hook holds.
 */
struct ScriptFunction {
    int pack = -1;    /**< Number of the pack it belongs to. */
    int failures = 0; /**< Errors in a row. */
};

/**
 * A handler that was added while handlers were being called.
 */
struct PendingHandler {
    std::size_t hook = 0; /**< Hook the handler belongs to. */
    Handler     handler;  /**< Handler to insert. */
};

Handlers                                handlers;                /**< Handlers of all packs. */
std::vector<PendingHandler>             pending;                 /**< Handlers to insert once no hook runs. */
int                                     hook_depth = 0;          /**< Hooks whose handlers are being called. */
std::vector<RunningPack>                packs;                   /**< Packs in load order. */
std::unordered_map<int, ScriptFunction> script_functions;        /**< Script functions by handle. */
std::vector<SDL_SharedObject *>         libraries;               /**< Loaded modules. */
int                                     running = -1;            /**< Number of the pack whose code runs, or -1. */
std::string_view                        running_place;           /**< Hook or other place that led to the running code. */
bool                                    module_starting = false; /**< Whether ct_mod_start runs. */
bool                                    script_starting = false; /**< Whether a start script runs. */
SaveRecord                              save_record;             /**< Notes of the current game and packs of its save. */

/**
 * Returns the pack with a number, or null for the game itself.
 */
RunningPack *PackAt(int number) {
    return number >= 0 && std::cmp_less(number, packs.size()) ? &packs[static_cast<std::size_t>(number)] : nullptr;
}

/**
 * Marks the running code as a pack's, also for crash reports, until it goes out of scope.
 */
class PackScope {
public:
    PackScope(int pack, std::string_view place) : previous_pack(running), previous_place(running_place) { Set(pack, place); }

    ~PackScope() { Set(previous_pack, previous_place); }

    PackScope(const PackScope &) = delete;
    PackScope &operator=(const PackScope &) = delete;

private:
    static void Set(int pack, std::string_view place) {
        running = pack;
        running_place = place;
        const RunningPack *owner = PackAt(pack);
        CrashContextSet(CrashKey::Mod, owner != nullptr ? std::string_view(owner->id) : "");
        CrashContextSet(CrashKey::Hook, place);
    }

    int              previous_pack;  /**< Pack that ran before. */
    std::string_view previous_place; /**< Place that ran before. */
};

/**
 * Returns the name of a pack for the log.
 */
std::string_view NameOf(int number) {
    const RunningPack *pack = PackAt(number);
    return pack != nullptr ? std::string_view(pack->name) : "the game";
}

/**
 * Inserts a handler behind those with the same or a higher order.
 */
void Insert(std::size_t hook, const Handler &handler) {
    std::vector<Handler> &list = handlers[hook];
    list.insert(std::ranges::find_if(list, [&](const Handler &other) { return other.order < handler.order; }), handler);
}

/**
 * Reports once for each handler that was not asked which other pack took over.
 */
void ReportPassed(std::span<Handler> list, std::size_t taker, std::string_view hook) {
    const Handler &winner = list[taker];
    for (Handler &other : list.subspan(taker + 1)) {
        if (!other.passed_reported && other.pack != winner.pack && winner.order != kFirst) {
            other.passed_reported = true;
            CT_LOG_WARN(Script, "mod: {} took over {}, so {} was not asked; the pack that loads later goes first (said once)",
                        NameOf(winner.pack), hook, NameOf(other.pack));
        }
    }
}

/**
 * Returns the file of a pack's module. A name without an extension gets the one of the system the game runs on, so one
 * pack can bring a file for each.
 */
std::filesystem::path ModuleFile(const datapacks::PackInfo &pack) {
#ifdef _WIN32
    constexpr const char *extension = ".dll";
#elifdef __APPLE__
    constexpr const char *extension = ".dylib";
#else
    constexpr const char *extension = ".so";
#endif
    std::filesystem::path file = pack.location / std::filesystem::path(std::u8string(pack.module.begin(), pack.module.end()));
    if (!file.has_extension()) {
        file += extension;
    }
    return file;
}

/**
 * Adds a handler of the running pack to a hook; false when the game has no such hook.
 */
bool AddHandler(std::string_view hook, CtFunction function, void *user, int order) {
    const auto *const found = std::ranges::find(kHookNames, hook);
    if (found == kHookNames.end() || function == nullptr) {
        return false;
    }
    const auto    index = static_cast<std::size_t>(found - kHookNames.begin());
    const Handler handler{.function = function, .user = user, .pack = running, .order = order};
    if (hook_depth > 0) {
        pending.push_back({.hook = index, .handler = handler});
    } else {
        Insert(index, handler);
    }
    return true;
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

/**
 * Keeps a note in the current game, or removes it when there is no text; false when a save could not hold it.
 */
bool KeepNote(const std::string &name, std::optional<std::string_view> text) {
    Texts &notes = save_record.notes;
    if (name.empty() || !IsText(name)) {
        return false;
    }
    if (!text) {
        notes.erase(name);
        return true;
    }
    std::size_t total = name.size() + text->size();
    for (const auto &[other, noted] : notes) {
        total += other == name ? 0 : other.size() + noted.size();
    }
    if (text->size() > kMaxNoteBytes || total > kMaxNotesBytes || !IsText(*text)) {
        CT_LOG_ERROR(Script, "mod: the note {} is too long or not UTF-8; not kept", name);
        return false;
    }
    notes.insert_or_assign(name, std::string(*text));
    return true;
}

/**
 * Returns a text by name, or null when there is none.
 */
const char *FindText(const Texts &texts, const std::string &name) {
    const auto found = texts.find(name);
    return found == texts.end() ? nullptr : found->second.c_str();
}

/**
 * Writes a native module message to the script log.
 */
void HostLog(const char *text) {
    CT_LOG_INFO(Script, "mod: {}", text != nullptr ? text : "");
}

/**
 * Registers a handler at the calling pack's priority.
 */
int HostOn(const char *hook, CtFunction handler, void *user) {
    return AddHandler(hook != nullptr ? hook : "", handler, user, running) ? 1 : 0;
}

/**
 * Registers a handler ahead of normal pack handlers.
 */
int HostOnFirst(const char *hook, CtFunction handler, void *user) {
    return AddHandler(hook != nullptr ? hook : "", handler, user, kFirst) ? 1 : 0;
}

/**
 * Returns the current pack ID and optionally its load position.
 */
const char *HostRunning(int *place) {
    if (place != nullptr) {
        *place = running;
    }
    const RunningPack *pack = PackAt(running);
    return pack != nullptr ? pack->id.c_str() : "";
}

/**
 * Publishes a native function during module startup.
 */
void HostAddFunction(const char *name, CtFunction function, void *user) {
    RunningPack *pack = PackAt(running);
    if (name != nullptr && function != nullptr && module_starting && pack != nullptr) {
        pack->functions.push_back({.name = name, .function = function, .user = user});
    }
}

/**
 * Invokes a registered script callback with its original pack context and failure limit.
 */
int HostCall(int handle, const CtValue *arguments, int count, CtValue *results, int capacity) {
    const auto found = script_functions.find(handle);
    if (found == script_functions.end() || count < 0 || capacity < 0 || (count > 0 && arguments == nullptr) || (capacity > 0 && results == nullptr)) {
        return -1;
    }
    // References survive a rehash if the callback registers another function.
    ScriptFunction    &function = found->second;
    const int          owner = function.pack;
    const RunningPack *pack = PackAt(owner);
    if (function.failures >= kMaxFailures || (pack != nullptr && pack->off)) {
        return -1;
    }
    const PackScope scope(owner, running_place);
    const int       written = luau_runtime::CallFunction(handle, {arguments, static_cast<std::size_t>(count)},
                                                         {results, static_cast<std::size_t>(capacity)});

    function.failures = written < 0 ? function.failures + 1 : 0;
    if (function.failures == kMaxFailures) {
        CT_LOG_ERROR(Script, "mod: a script function of {} failed {} times in a row; it is not called again", NameOf(owner), kMaxFailures);
    }
    return written;
}

/**
 * Looks up a fully qualified save key.
 */
const char *HostNote(const char *name) {
    return FindText(save_record.notes, name != nullptr ? name : "");
}

/**
 * Updates or removes a fully qualified save key.
 */
int HostKeep(const char *name, const char *text) {
    return KeepNote(name != nullptr ? name : "", text != nullptr ? std::optional<std::string_view>(text) : std::nullopt) ? 1 : 0;
}

/**
 * Returns the version of a pack recorded in the loaded save.
 */
const char *HostSavedVersion(const char *pack) {
    return FindText(save_record.packs, vfs::FoldKey(pack != nullptr ? pack : ""));
}

/**
 * What modules receive when they start.
 */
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
    .saved_version = HostSavedVersion,
};

/**
 * Writes the text of an error as the result of a script function.
 */
int ScriptError(CtValue *results, const char *text) {
    results[0] = {.type = CT_TEXT, .number = 0, .text = text};
    return -1;
}

/**
 * Writes a text, or nil when there is none, as the result of a script function.
 */
int ScriptText(CtValue *results, const char *text) {
    results[0] = {.type = text != nullptr ? CT_TEXT : CT_NIL, .number = 0, .text = text};
    return 1;
}

/**
 * Writes a truth value as the result of a script function.
 */
int ScriptBoolean(CtValue *results, bool value) {
    results[0] = {.type = CT_BOOLEAN, .number = value ? 1.0 : 0.0, .text = nullptr};
    return 1;
}

/**
 * Calls the script function whose handle is the user value.
 */
int CallScriptHandler(void *user, const CtValue *arguments, int count, CtValue *results, int capacity) {
    return HostCall(static_cast<int>(std::bit_cast<std::intptr_t>(user)), arguments, count, results, capacity);
}

/**
 * Script function on(hook, handler).
 */
int ScriptOn(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int /*capacity*/) {
    if (count < 2 || arguments[0].type != CT_TEXT || arguments[1].type != CT_FUNCTION) {
        return ScriptError(results, "on expects the name of a hook and a function");
    }
    // Scene scripts run again and again, and each run would leave another handler behind.
    if (!script_starting) {
        return ScriptError(results, "on only works while the start script of a pack runs");
    }
    void *const handle = std::bit_cast<void *>(static_cast<std::intptr_t>(arguments[1].number));
    return ScriptBoolean(results, AddHandler(arguments[0].text, CallScriptHandler, handle, running));
}

/**
 * Puts the running pack's id before the name of a note, so that packs cannot meet.
 */
std::string ScriptNoteName(const char *name) {
    return packs[static_cast<std::size_t>(running)].id + "/" + name;
}

/**
 * Script function note(name).
 */
int ScriptNote(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int /*capacity*/) {
    if (PackAt(running) == nullptr || count < 1 || arguments[0].type != CT_TEXT) {
        return ScriptError(results, "note expects a name");
    }
    return ScriptText(results, FindText(save_record.notes, ScriptNoteName(arguments[0].text)));
}

/**
 * Script function keep(name, text).
 */
int ScriptKeep(void * /*user*/, const CtValue *arguments, int count, CtValue *results, int /*capacity*/) {
    const bool removes = count == 1 || (count > 1 && arguments[1].type == CT_NIL);
    if (PackAt(running) == nullptr || count < 1 || arguments[0].type != CT_TEXT || (!removes && arguments[1].type != CT_TEXT)) {
        return ScriptError(results, "keep expects a name and a text or nil");
    }
    return ScriptBoolean(results, KeepNote(ScriptNoteName(arguments[0].text), removes ? std::nullopt : std::optional<std::string_view>(arguments[1].text)));
}

/**
 * Script function saved_version().
 */
int ScriptSavedVersion(void * /*user*/, const CtValue * /*arguments*/, int /*count*/, CtValue *results, int /*capacity*/) {
    const RunningPack *pack = PackAt(running);
    return ScriptText(results, pack != nullptr ? FindText(save_record.packs, pack->id) : nullptr);
}

/**
 * Reports whether a handler gave a number that the game can use.
 */
bool IsNumber(const CtValue &value) {
    return (value.type == CT_NUMBER || value.type == CT_BOOLEAN) && std::isfinite(value.number);
}

/**
 * Loads and starts a pack's module; false when it does not run.
 */
bool StartModule(const datapacks::PackInfo &pack) {
    const std::string file = PathsDisplay(ModuleFile(pack));
    SDL_SharedObject *library = SDL_LoadObject(file.c_str());
    const auto        symbol = library != nullptr ? SDL_LoadFunction(library, CT_MOD_START) : nullptr;
    if (symbol == nullptr) {
        CT_LOG_ERROR(Script, "mod: {}: cannot load {}: {}", pack.name, file, SDL_GetError());
        SDL_UnloadObject(library);
        return false;
    }
    // Code outside the game may still point into the library, so it stays loaded even when it does not start.
    libraries.push_back(library);
    module_starting = true;
    // SDL erases the signature of the exported C entry point.
    const auto start = std::bit_cast<CtModStart>(symbol); // NOLINT(bugprone-bitwise-pointer-cast)
    const int  result = start(&kHost);
    module_starting = false;
    if (result != 0) {
        CT_LOG_ERROR(Script, "mod: {}: {} does not start ({})", pack.name, pack.module, result);
        return false;
    }
    CT_LOG_INFO(Script, "mod: {} runs {}", pack.name, pack.module);
    return true;
}

/**
 * Runs a pack's start script; false when it fails.
 */
bool StartScript(const datapacks::PackInfo &pack) {
    script_starting = true;
    const bool started = luau_runtime::RunStartScript(pack.id, pack.start);
    script_starting = false;
    if (started) {
        CT_LOG_INFO(Script, "mod: {} started {}", pack.name, pack.start);
    }
    return started;
}

/**
 * Turns off a pack that failed and those that need it, with their files, handlers and functions.
 */
void TurnOff(const datapacks::PackInfo &failed) {
    CT_LOG_ERROR(Script, "mod: {} failed to start, so the whole pack is off", failed.name);
    for (const std::string &id : datapacks::Drop(failed.id)) {
        const int number = FindPack(id);
        if (RunningPack *pack = PackAt(number)) {
            pack->off = true;
            pack->functions.clear();
            for (std::vector<Handler> &list : handlers) {
                std::erase_if(list, [&](const Handler &handler) { return handler.pack == number; });
            }
        }
    }
    luau_runtime::ForgetModules();
    DataReadRefresh();
}

} // namespace

void SkipCrashedPack() {
    datapacks::SetSkipped(CrashLastPack());
}

void Start() {
    const std::vector<datapacks::PackInfo> enabled = datapacks::Enabled();
    packs.clear();
    for (const datapacks::PackInfo &pack : enabled) {
        packs.push_back({.id = vfs::FoldKey(pack.id), .name = pack.name, .version = pack.version, .saved = pack.changes_game, .functions = {}});
    }
    for (std::size_t index = 0; index < enabled.size(); ++index) {
        const datapacks::PackInfo &pack = enabled[index];
        if (packs[index].off || (pack.module.empty() && pack.start.empty())) {
            continue;
        }
        const PackScope scope(static_cast<int>(index), "start");
        // Native and script startup share a single rollback boundary.
        const auto filters = std::tuple(draw_filter, texture_room, collision_filter);
        auto       notes = save_record.notes;
        if ((!pack.module.empty() && !StartModule(pack)) || (!pack.start.empty() && !StartScript(pack))) {
            std::tie(draw_filter, texture_room, collision_filter) = filters;
            save_record.notes = std::move(notes);
            TurnOff(pack);
        }
    }
    Fire(Hook::GameReady);
}

bool Fire(Hook hook, std::span<const float> values, std::span<float> answers) {
    const auto            hook_index = static_cast<std::size_t>(hook);
    std::vector<Handler> &list = handlers[hook_index];
    if (list.empty()) {
        return false;
    }
    std::array<CtValue, kMaxValues> given{};
    const std::size_t               count = std::min(values.size(), given.size());
    for (std::size_t index = 0; index < count; ++index) {
        given[index] = {.type = CT_NUMBER, .number = values[index], .text = nullptr};
    }
    const std::size_t asked = std::min({answers.size(), kMaxAnswers, count});

    // Defer registration until the outermost dispatch releases its references.
    ++hook_depth;
    bool taken = false;
    for (std::size_t index = 0; index < list.size(); ++index) {
        const Handler                       &handler = list[index];
        const PackScope                      scope(handler.pack, kHookNames[hook_index]);
        std::array<CtValue, kMaxAnswers + 1> results{};
        const int                            written = handler.function(handler.user, given.data(), static_cast<int>(count), results.data(), static_cast<int>(asked + 1));
        for (std::size_t answer = 0; answer < asked; ++answer) {
            // Several consumers convert the float to int. Check the rounded value before that conversion.
            const auto &result = results[answer + 1];
            if (std::cmp_greater(written, answer + 1) && IsNumber(result) &&
                result.number >= std::numeric_limits<int>::min() && result.number <= std::nextafter(static_cast<float>(std::numeric_limits<int>::max()), 0.0f)) {
                answers[answer] = static_cast<float>(result.number);
                // The answers are the last of the values, and the next handler is told the change.
                given[count - asked + answer].number = answers[answer];
            }
        }
        if (written > 0 && IsNumber(results[0]) && results[0].number != 0) {
            ReportPassed(list, index, kHookNames[hook_index]);
            taken = true;
            break;
        }
    }
    if (--hook_depth == 0) {
        for (const PendingHandler &added : pending) {
            Insert(added.hook, added.handler);
        }
        pending.clear();
    }
    return taken;
}

SaveRecord WriteSave() {
    Fire(Hook::SaveWrite);
    SaveRecord record = save_record;
    for (const RunningPack &pack : packs) {
        if (pack.saved && !pack.off) {
            record.packs.insert_or_assign(pack.id, pack.version);
        }
    }
    return record;
}

void ReadSave(SaveRecord record) {
    save_record = std::move(record);
    for (const auto &[id, version] : save_record.packs) {
        const RunningPack *pack = PackAt(FindPack(id));
        if (pack == nullptr || pack->off) {
            CT_LOG_WARN(Script, "mod: this game was saved with the datapack {}, which is not enabled", id);
        } else if (pack->version != version) {
            CT_LOG_INFO(Script, "mod: this game was saved with version \"{}\" of the datapack {}, which is \"{}\" now", version, id, pack->version);
        }
    }
    Fire(Hook::SaveRead);
}

void NewSave() {
    save_record = {};
    Fire(Hook::SaveNew);
}

std::span<const Function> Functions(std::string_view pack) {
    const RunningPack *found = PackAt(FindPack(pack));
    return found != nullptr ? std::span<const Function>(found->functions) : std::span<const Function>();
}

std::span<const Function> ScriptFunctions() {
    static const std::array functions = {
        Function{.name = "on",            .function = ScriptOn          },
        Function{.name = "note",          .function = ScriptNote        },
        Function{.name = "keep",          .function = ScriptKeep        },
        Function{.name = "saved_version", .function = ScriptSavedVersion},
    };
    return PackAt(running) != nullptr ? std::span<const Function>(functions) : std::span<const Function>();
}

int FindPack(std::string_view id) {
    const auto found = std::ranges::find(packs, vfs::FoldKey(id), &RunningPack::id);
    return found == packs.end() ? -1 : static_cast<int>(found - packs.begin());
}

void RunAs(int pack, const std::function<void()> &work) {
    if (packs.empty()) {
        work();
        return;
    }
    const PackScope scope(pack, pack >= 0 ? "script" : "");
    work();
}

void OwnFunction(int handle) {
    script_functions.insert_or_assign(handle, ScriptFunction{.pack = running});
}

void Stop() {
    handlers = {};
    pending.clear();
    script_functions.clear();
    packs.clear();
    draw_filter = nullptr;
    texture_room = {};
    collision_filter = nullptr;
    save_record = {};
    for (SDL_SharedObject *library : libraries) {
        SDL_UnloadObject(library);
    }
    libraries.clear();
}

} // namespace dc2::mods
