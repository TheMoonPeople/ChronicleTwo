#include "qol_hotkeys.hpp"

#include <SDL3/SDL.h>

#include "log/log.hpp"
#include "platform/clock.hpp"
#include "platform/config.hpp"
#include "platform/display.hpp"
#include "present.hpp"

namespace {

struct Edge {
    bool down = false;
    // True once on the press.
    bool Pressed(bool now) {
        const bool pressed = now && !down;
        down = now;
        return pressed;
    }
};

Edge g_fullscreen_key;

void ToggleFullscreen() {
    Config config = ConfigGet();
    config.fullscreen = !config.fullscreen;
    const bool saved = DisplayApply([&] { return ConfigChange(config); });
    PresentToast(ConfigGet().fullscreen ? "FULLSCREEN" : "WINDOWED");
    CT_LOG_INFO(Main, "qol: fullscreen {} (saved {})", ConfigGet().fullscreen, saved);
}

} // namespace

void QolPollHotkeys() {
    // Headless and replay runs have no keyboard.
    if (ClockUnbounded()) {
        return;
    }
    int         count = 0;
    const bool *keys = SDL_GetKeyboardState(&count);
    if (keys == nullptr) {
        return;
    }
    const auto key = [&](SDL_Scancode code) { return static_cast<int>(code) < count && keys[code]; };
    const bool alt = key(SDL_SCANCODE_LALT) || key(SDL_SCANCODE_RALT);
    const bool enter = key(SDL_SCANCODE_RETURN) || key(SDL_SCANCODE_KP_ENTER);
    if (g_fullscreen_key.Pressed(key(SDL_SCANCODE_F11) || (alt && enter))) {
        ToggleFullscreen();
    }
}
