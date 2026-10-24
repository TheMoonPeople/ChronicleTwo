#include "qol_hotkeys.hpp"

#include <SDL3/SDL.h>

#include <format>
#include <string>

#include "audio_init.hpp"
#include "log/log.hpp"
#include "platform/clock.hpp"
#include "platform/config.hpp"
#include "platform/display.hpp"
#include "present.hpp"
#include "rea_mod.hpp"

namespace {

constexpr int    kMaxSpeed = 3;
constexpr double kLimiterFps = 60.0;

int  g_speed = 1;     // F4 multiplier: 1, 2 or 3
bool g_turbo = false; // T / pad toggle: 1.5x on top of the multiplier
constexpr double kTurboFactor = 1.5;
bool g_quick_save = false;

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
Edge g_speed_key;
Edge g_limiter_key;
Edge g_quick_save_key;
Edge g_turbo_key;
Edge g_turbo_pad;

// game.rea_base_speed_110 (REA mod, PC port): PCSX2's 110% as a whole-game base the F4 multiplier and turbo stack on.
constexpr double kReaBaseSpeed = 1.1;
double           g_applied = 1.0;

double Effective() {
    const double base = ReaMod(&Config::rea_base_speed_110) ? kReaBaseSpeed : 1.0;
    return base * g_speed * (g_turbo ? kTurboFactor : 1.0);
}

void ApplySpeed() {
    g_applied = Effective();
    ClockSetTickRate(kConfigTickRateDefault * Effective());
    // Audio stays on wall time at every speed (REA rule: pitch and song tempo never change); recorded only.
    AudioSetSpeed(Effective());
}

std::string SpeedText() {
    return g_turbo ? std::format("SPEED {:g}X (TURBO ON)", Effective()) : std::format("SPEED {}X", g_speed);
}

// The configured turbo pad button held on any connected gamepad.
bool TurboPadHeld(const std::string &name) {
    if (name.empty()) {
        return false;
    }
    const SDL_GamepadButton button = SDL_GetGamepadButtonFromString(name.c_str());
    if (button == SDL_GAMEPAD_BUTTON_INVALID) {
        return false;
    }
    int             count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    bool            held = false;
    for (int i = 0; ids != nullptr && i < count && !held; ++i) {
        if (SDL_Gamepad *pad = SDL_GetGamepadFromID(ids[i])) {
            held = SDL_GetGamepadButton(pad, button);
        }
    }
    SDL_free(ids);
    return held;
}

bool ApplyConfig(const Config &config) {
    return DisplayApply([&] { return ConfigChange(config); });
}

void ToggleFullscreen() {
    Config config = ConfigGet();
    config.fullscreen = !config.fullscreen;
    const bool saved = ApplyConfig(config);
    PresentToast(ConfigGet().fullscreen ? "FULLSCREEN" : "WINDOWED");
    CT_LOG_INFO(Main, "qol: fullscreen {} (saved {})", ConfigGet().fullscreen, saved);
}

void ToggleLimiter() {
    Config     config = ConfigGet();
    const bool on = !(config.max_fps > 0.0);
    config.max_fps = on ? kLimiterFps : 0.0;
    config.present_mode = on ? ConfigPresentMode::Fifo : ConfigPresentMode::Mailbox;
    ApplyConfig(config);
    PresentToast(on ? "FRAME LIMIT 60 FPS" : "FRAME LIMIT OFF");
    CT_LOG_INFO(Main, "qol: frame limiter {}", on ? "on" : "off");
}

} // namespace

int QolSpeed() { return g_speed; }

bool QolTurbo() { return g_turbo; }

double QolEffectiveSpeed() { return Effective(); }

void QolSetSpeed(int speed) {
    g_speed = speed < 1 ? 1 : (speed > kMaxSpeed ? kMaxSpeed : speed);
    ApplySpeed();
}

void QolSetTurbo(bool on) {
    g_turbo = on;
    ApplySpeed();
}

bool QolTakeQuickSave() {
    const bool take = g_quick_save;
    g_quick_save = false;
    return take;
}

void QolPollHotkeys() {
    // Headless and replay runs keep their timing: the unbounded clock has no keyboard.
    if (ClockUnbounded()) {
        return;
    }
    // Picks up game.rea_base_speed_110 at start-up and when it is toggled in the options.
    if (Effective() != g_applied) {
        ApplySpeed();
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
    if (g_speed_key.Pressed(key(SDL_SCANCODE_F4) && !alt)) {
        QolSetSpeed(g_speed % kMaxSpeed + 1);
        PresentToast(SpeedText());
        CT_LOG_INFO(Main, "qol: speed {}x (effective {:g}x)", g_speed, Effective());
    }
    if (g_limiter_key.Pressed(key(SDL_SCANCODE_F6))) {
        ToggleLimiter();
    }
    const Config     &config = ConfigGet();
    const SDL_Scancode turbo_code =
        config.turbo_key.empty() ? SDL_SCANCODE_UNKNOWN : SDL_GetScancodeFromName(config.turbo_key.c_str());
    const bool turbo_key = turbo_code != SDL_SCANCODE_UNKNOWN && key(turbo_code) && !alt;
    const bool turbo_pad = TurboPadHeld(config.turbo_pad_button);
    if (g_turbo_key.Pressed(turbo_key) | g_turbo_pad.Pressed(turbo_pad)) {
        QolSetTurbo(!g_turbo);
        PresentToast(g_turbo ? SpeedText() : std::format("TURBO OFF  SPEED {}X", g_speed));
        CT_LOG_INFO(Main, "qol: turbo {} (effective {:g}x)", g_turbo, Effective());
    }
    if (g_quick_save_key.Pressed(key(SDL_SCANCODE_F5))) {
        g_quick_save = true;
    }
}
