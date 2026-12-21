#pragma once

#include "engine/deuteros_atari_start_menu_session.hpp"
#include <SDL3/SDL_events.h>

namespace eon {
// Physical number-row keys correspond to the source Atari make codes.
// The session samples the source keyboard separately from SDL event delivery.
[[nodiscard]] inline bool handle_atari_start_menu_sdl_event(
    AtariStartMenuSession& session, const SDL_Event& event) {
    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        session.set_number_make(0);
        session.poll();
        return true;
    }
    if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) return false;
    unsigned make = 0;
    switch (event.key.scancode) {
    case SDL_SCANCODE_1: make = 2; break;
    case SDL_SCANCODE_2: make = 3; break;
    case SDL_SCANCODE_3: make = 4; break;
    default: return false;
    }
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.repeat) return true;
    session.set_number_make(event.type == SDL_EVENT_KEY_DOWN ? make : 0);
    // Poll on delivered transitions so short taps survive a host frame.
    session.poll();
    return true;
}
} // namespace eon
