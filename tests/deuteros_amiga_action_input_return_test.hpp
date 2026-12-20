#pragma once

#include "engine/runtime_host.hpp"

#include <algorithm>
#include <cassert>

// Invoke after the host has reached the action's button-release wait.
inline void test_deuteros_amiga_action_input_return(eon::RuntimeHost& host) {
    using namespace eon;
    const auto waiting = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(waiting && waiting->native_callback_action_input_return
        && waiting->native_callback_action_input_return->waiting_for_release
        && waiting->native_callback_action_input_return->stop_before_address == 0x1f3ea);
    const auto release = host.observe_deuteros_amiga_sdl_input_event({
        DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up, 0, 1, 0, 250, 150, false});
    assert(release.accepted && !release.title_hit_selection_boundary);
    const auto resumed = host.deuteros_amiga_title_dependency_chain_checkpoint();
    const auto memory = host.native_runtime_memory_checkpoint();
    assert(resumed && memory && resumed->native_callback_action_input_return);
    const auto& input = *resumed->native_callback_action_input_return;
    assert(input.eon_applied && !input.original_execution_observed && input.selector_resumed
        && !input.waiting_for_release && !(input.input_word & 3U) && input.stop_before_address == 0x223f0);
    const auto byte = [&](std::uint32_t address) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address};
        const auto cell = std::lower_bound(memory->initialized_bytes.begin(), memory->initialized_bytes.end(),
            location, [](const auto& item, const auto& target) { return item.location < target; });
        assert(cell != memory->initialized_bytes.end() && cell->location == location);
        return cell->value;
    };
    assert(byte(0x1ffd9) == 0 && byte(0x222be) == 0 && byte(0x1ffd8) == 1);
}
