#pragma once

#include "engine/runtime_host.hpp"

#include <stdexcept>
#include <string>

namespace eon::test {

// Invoke after the genuine English Amiga Earth City input gate has opened.
inline void check_deuteros_amiga_continuous_session(RuntimeHost& host) {
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto send = [&host](Kind kind, std::uint16_t x, std::uint16_t y) {
        auto result = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!result.accepted || result.title_hit_selection_boundary)
            throw std::runtime_error("Deuteros continuous input " + std::to_string(static_cast<int>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + result.title_hit_selection_boundary.value_or(result.error));
        return result;
    };
    send(Kind::mouse_motion, 32, 136);
    send(Kind::mouse_button_down, 32, 136);
    auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_training_entry)
        throw std::runtime_error("Deuteros continuous Training entry unavailable");
    send(Kind::mouse_button_up, 32, 136);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_callback_action_wait)
        throw std::runtime_error("Deuteros continuous Time wait unavailable");
    const auto generation = state->native_callback_action_wait->generation;
    bool clock_advanced = false;
    for (unsigned pulse = 0; pulse < 64; ++pulse) {
        const auto tick = host.tick_deuteros_amiga_vblank(generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros continuous Time VBL: " + tick.error);
        if (tick.title_clock_status_applied) { clock_advanced = true; break; }
    }
    if (!clock_advanced) throw std::runtime_error("Deuteros continuous Time clock unavailable");
    send(Kind::mouse_button_up, 32, 24);
    send(Kind::mouse_motion, 64, 136);
    send(Kind::mouse_button_down, 64, 136);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_entry) {
        // The first press may resume the Time action's input wait. A new
        // selection requires a separate click after that press is released.
        send(Kind::mouse_button_up, 64, 136);
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    }
    if (!state || !state->native_research_entry)
        throw std::runtime_error("Deuteros continuous Research entry unavailable");
    const auto research_generation = state->native_research_entry->generation;
    send(Kind::mouse_button_up, 64, 136);
    send(Kind::mouse_motion, 266, 60);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_motion
        || state->native_research_descriptor_motion->hit.cell != 5)
        throw std::runtime_error("Deuteros continuous Research first grid selection unavailable");
    send(Kind::mouse_button_down, 266, 60);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_service)
        throw std::runtime_error("Deuteros continuous Research first grid action unavailable");
    send(Kind::mouse_button_up, 266, 60);
    send(Kind::mouse_motion, 266, 52);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_motion
        || state->native_research_descriptor_motion->hit.cell != 4)
        throw std::runtime_error("Deuteros continuous Research second grid selection unavailable");
    const auto second_click = send(Kind::mouse_button_down, 266, 52);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_service
        || state->native_research_descriptor_service->selection_sequence != second_click.checkpoint.host_event_count)
        throw std::runtime_error("Deuteros continuous Research second grid action unavailable");
    send(Kind::mouse_button_up, 266, 52);
    bool clock_status_applied = false;
    for (unsigned pulse = 0; pulse < 52; ++pulse) {
        const auto tick = host.tick_deuteros_amiga_vblank(research_generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros continuous Research VBL: " + tick.error);
        clock_status_applied |= tick.title_clock_status_applied;
    }
    if (!clock_status_applied)
        throw std::runtime_error("Deuteros continuous Research clock status unavailable");
}

} // namespace eon::test
