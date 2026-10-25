#include "rea_packs.hpp"

#include <system_error>

#include "platform/config.hpp"
#include "rea_mod.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

std::filesystem::path ExecutableDirectory() {
#ifdef _WIN32
    wchar_t     buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length > 0 && length < MAX_PATH) {
        return std::filesystem::path(buffer).parent_path();
    }
#endif
    std::error_code error;
    return std::filesystem::current_path(error);
}

} // namespace

std::vector<std::filesystem::path> ReaPackNames() {
    std::vector<std::filesystem::path> names;
    const Config &config = ConfigGet();
    // 0.0.0.28: the logo colours and Max's black-and-white outfit are fixed parts of the mod, not settings; the
    // game.rea_logo_colors / game.rea_max_outfit keys stay in the config for dev use but are ignored here.
    if (!g_rea_force_retail && config.rea_mod) {
        names.emplace_back("logo_colors");
        names.emplace_back("max_outfit_C");
    }
    if (ReaMod(&Config::rea_sewer_nowalls)) {
        names.emplace_back("sewer_nowalls");
    }
    return names;
}

std::vector<std::filesystem::path> ReaPackDirectories() {
    std::vector<std::filesystem::path> directories;
    const auto                         root = ExecutableDirectory() / "rea_packs";
    for (const auto &name : ReaPackNames()) {
        std::error_code error;
        if (std::filesystem::is_directory(root / name, error)) {
            directories.push_back(root / name);
        }
    }
    return directories;
}
