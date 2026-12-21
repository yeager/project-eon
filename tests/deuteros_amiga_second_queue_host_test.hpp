#pragma once
#include "engine/runtime_host.hpp"
#include <algorithm>
#include <stdexcept>

namespace eon::test {
inline void check_second_training_queue(RuntimeHost& host) {
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto send = [&](Kind kind, std::uint16_t x, std::uint16_t y) {
        const auto r = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!r.accepted || r.title_hit_selection_boundary)
            throw std::runtime_error("Second Training input " + std::to_string(static_cast<unsigned>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + r.title_hit_selection_boundary.value_or(r.error));
    };
    const auto word = [&](std::uint32_t at) {
        const auto snap = host.native_runtime_memory_checkpoint();
        if (!snap) throw std::runtime_error("Second Training memory unavailable");
        const auto byte = [&](std::uint32_t address) {
            const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::linear, std::nullopt, address};
            const auto it = std::lower_bound(snap->initialized_bytes.begin(), snap->initialized_bytes.end(), loc,
                [](const auto& cell, const auto& key) { return cell.location < key; });
            if (it == snap->initialized_bytes.end() || it->location != loc)
                throw std::runtime_error("Second Training byte unavailable");
            return static_cast<unsigned>(it->value);
        };
        return byte(at) * 256U + byte(at + 1U);
    };
    send(Kind::mouse_motion, 32, 136);
    send(Kind::mouse_button_down, 32, 136);
    const auto training = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!training || !training->native_training_entry)
        throw std::runtime_error("Second Training entry unavailable");
    const auto generation = training->native_training_entry->generation;
    send(Kind::mouse_button_up, 32, 136);
    const auto first = word(0x19d5a), second = word(0x19d5c);
    send(Kind::mouse_motion, 215, 122);
    send(Kind::mouse_button_down, 215, 122);
    send(Kind::mouse_button_up, 215, 122);
    if (word(0x19d5a) != first || word(0x19d5c) != second + 1U)
        throw std::runtime_error("Second Training input changed the wrong queue");
    send(Kind::mouse_motion, 198, 122);
    send(Kind::mouse_button_down, 198, 122);
    send(Kind::mouse_button_up, 198, 122);
    if (word(0x19d5a) != first || word(0x19d5c) != second)
        throw std::runtime_error("Second Training decrement changed the wrong queue");
    send(Kind::mouse_motion, 215, 122);
    send(Kind::mouse_button_down, 215, 122);
    send(Kind::mouse_button_up, 215, 122);
    if (word(0x19d5a) != first || word(0x19d5c) != second + 1U)
        throw std::runtime_error("Second Training increment did not restore the queue");
    send(Kind::mouse_motion, 32, 72);
    send(Kind::mouse_button_down, 32, 72);
    send(Kind::mouse_button_up, 32, 72);
    {
        const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!state || !state->native_earth_city_input_gate || !state->native_earth_city_released_selector)
            throw std::runtime_error("Second Training City released gate unavailable");
    }
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned turn = 0; turn < 64 && !word(0x19dc6); ++turn) {
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Second Training VBL: " + tick.error);
        }
        if (!word(0x19dc6)) {
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
        }
    }
    if (!word(0x19dc6) || word(0x19dfc))
        throw std::runtime_error("Second Training did not allocate its selected team");
}
}
