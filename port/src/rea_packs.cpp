#include "rea_packs.hpp"

#include <random>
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

std::pair<int, int> ReaHatShoeShuffle() {
    static const std::pair<int, int> pick = [] {
        std::random_device               device;
        std::uniform_int_distribution<> three(0, 2);
        const int                        hat = three(device);
        return std::pair<int, int>{hat, three(device)};
    }();
    return pick;
}

std::vector<std::filesystem::path> ReaPackNames() {
    std::vector<std::filesystem::path> names;
    const Config &config = ConfigGet();
    // 0.0.0.28: the logo colours and Max's black-and-white outfit are fixed parts of the mod, not settings; the
    // game.rea_logo_colors / game.rea_max_outfit keys stay in the config for dev use but are ignored here.
    if (!g_rea_force_retail && config.rea_mod) {
        names.emplace_back("logo_colors");
        names.emplace_back("max_outfit_C");
        // 0.0.0.29: Max's hat and boots shuffle at each start-up. Hat: black (pack 0), white, or green/purple;
        // boots: black (pack 0), green or purple. The overlays only replace the hat or boot texture pages.
        const auto [hat, shoe] = ReaHatShoeShuffle();
        if (hat > 0) {
            names.emplace_back("max_hat_" + std::to_string(hat));
        }
        if (shoe > 0) {
            names.emplace_back("max_shoe_" + std::to_string(shoe));
        }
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
