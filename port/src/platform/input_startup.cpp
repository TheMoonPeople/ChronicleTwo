#include "input_startup.hpp"

#include <SDL3/SDL_hints.h>

#include "platform/config.hpp"
#include "platform/input.hpp"
#include "platform/settings.hpp"

void InputApplyGameConfig(const HostSettings &settings) {
    auto input_settings = settings;
    input_settings.stick_invert_x = !settings.stick_invert_x;
    input_settings.stick_invert_y = !settings.stick_invert_y;
    InputApplyConfig(input_settings);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, ConfigGet().background_controller ? "1" : "0");
}

void InputInitForRun(bool devices_closed) {
    if (!devices_closed) {
        InputInit();
    }
    InputApplyGameConfig(SettingsGet());
}
