#include "platform/sdl_gamepad_registry.hpp"

#include <iostream>

int main() {
    if (!SDL_Init(SDL_INIT_GAMEPAD)) {
        std::cerr << SDL_GetError() << '\n';
        return 77;
    }
    SDL_VirtualJoystickDesc description;
    SDL_INIT_INTERFACE(&description);
    description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    description.naxes = SDL_GAMEPAD_AXIS_COUNT;
    description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    description.button_mask = (1U << SDL_GAMEPAD_BUTTON_COUNT) - 1U;
    description.axis_mask = (1U << SDL_GAMEPAD_AXIS_COUNT) - 1U;
    description.name = "Project Eon test gamepad";
    const auto id = SDL_AttachVirtualJoystick(&description);
    if (!id || !SDL_IsGamepad(id)) {
        if (id) SDL_DetachVirtualJoystick(id);
        SDL_Quit();
        return 77;
    }
    bool passed = false;
    {
        eon::SdlGamepadRegistry registry;
        registry.open_existing();
        SDL_Joystick* joystick = SDL_OpenJoystick(id);
        if (registry.contains(id) && registry.open(id) && joystick
            && SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true)) {
            SDL_UpdateJoysticks();
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && event.gbutton.which == id
                    && event.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) passed = true;
            }
        }
        if (joystick) SDL_CloseJoystick(joystick);
        registry.remove(id);
        passed = passed && !registry.contains(id);
        SDL_DetachVirtualJoystick(id);
    }
    SDL_Quit();
    if (!passed) std::cerr << "Virtual gamepad event or lifecycle failed\n";
    return passed ? 0 : 1;
}
