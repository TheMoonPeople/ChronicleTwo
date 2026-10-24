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
    if (ReaMod(&Config::rea_logo_colors)) {
        names.emplace_back("logo_colors");
    }
    if (!g_rea_force_retail && config.rea_mod && config.rea_max_outfit >= 1 && config.rea_max_outfit <= 3) {
        static const char *const kOutfits[] = {"max_outfit_A", "max_outfit_B", "max_outfit_C"};
        names.emplace_back(kOutfits[config.rea_max_outfit - 1]);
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
