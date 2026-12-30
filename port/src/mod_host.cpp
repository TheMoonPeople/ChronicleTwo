#include "mod_host.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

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
};

/**
 * One handler of a hook.
 */
struct Handler {
    CtFunction function = nullptr; /**< Function of the module. */
    void      *user = nullptr;     /**< Value the module wants back. */
};

using Handlers = std::array<std::vector<Handler>, kHookNames.size()>;

Handlers                                               handlers;
std::unordered_map<std::string, std::vector<Function>> published;            /**< Functions for scripts, by folded pack id. */
std::vector<Function>                                 *publishing = nullptr; /**< Functions of the module that starts. */

std::vector<SDL_SharedObject *> libraries; /**< The modules that run. */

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

int HostOn(const char *hook, CtFunction handler, void *user) {
    const auto found = std::ranges::find(kHookNames, std::string_view(hook != nullptr ? hook : ""));
    if (found == kHookNames.end() || handler == nullptr) {
        return 0;
    }
    handlers[static_cast<std::size_t>(found - kHookNames.begin())].push_back({handler, user});
    return 1;
}

void HostAddFunction(const char *name, CtFunction function, void *user) {
    if (name != nullptr && function != nullptr && publishing != nullptr) {
        publishing->push_back({name, function, user});
    }
}

int HostCall(int handle, const CtValue *arguments, int count, CtValue *results, int capacity) {
    return luau_runtime::CallFunction(handle, {arguments, static_cast<std::size_t>(std::max(count, 0))},
                                      {results, static_cast<std::size_t>(std::max(capacity, 0))});
}

constexpr CtHost kHost = {
    .size = sizeof(CtHost),
    .version = CT_MOD_API_VERSION,
    .log = HostLog,
    .on = HostOn,
    .add_function = HostAddFunction,
    .call = HostCall,
};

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

void Start() {
    for (const datapacks::PackInfo &pack : datapacks::Enabled()) {
        if (!pack.module.empty() && !StartModule(pack)) {
            continue;
        }
        if (!pack.start.empty() && luau_runtime::RunStartScript(pack.id, pack.start)) {
            CT_LOG_INFO(Script, "mod: {} started {}", pack.name, pack.start);
        }
    }
}

void Fire(Hook hook) {
    const std::vector<Handler> &list = handlers[static_cast<std::size_t>(hook)];
    // By index, because a handler may add another.
    for (std::size_t index = 0; index < list.size(); ++index) {
        const Handler          handler = list[index];
        std::array<CtValue, 1> results{};
        handler.function(handler.user, nullptr, 0, results.data(), static_cast<int>(results.size()));
    }
}

std::span<const Function> Functions(std::string_view pack) {
    const auto found = published.find(vfs::FoldKey(pack));
    return found == published.end() ? std::span<const Function>{} : std::span<const Function>(found->second);
}

void Stop() {
    handlers = {};
    published.clear();
    for (SDL_SharedObject *library : libraries) {
        SDL_UnloadObject(library);
    }
    libraries.clear();
}

} // namespace mod_host
