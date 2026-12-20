#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// One idle main-loop iteration after the energy panel returns. An empty
// console sample means DOS function 6 reported no character. Other keys must
// go through the separate console dispatch, including extended-key prefixes.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_energy_map_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy map idle poll requires the owned console and cursor";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.map_energy_panel || prior.map_navigation
        || prior.next_instruction != 0xd3db || prior.next_target != 0x0f05)
        return r;
    const auto console = advance_millennium_dos_console_poll(game, prior, memory, std::nullopt);
    if (!console.accepted) return console;
    // $d3de sees AL=0, then $d3d2 calls the cursor comparison service.
    // Do not skip its pointer/keyboard ownership checks or cursor movement.
    auto pointer = advance_millennium_dos_mouse_poll(game, console.checkpoint, memory, mouse);
    if (!pointer.accepted) return pointer;
    if (pointer.checkpoint.next_instruction != 0xd3d5) return pointer;
    if (memory.read_dos_owned_byte(prior.game_segment, 0xda1e) != 0) {
        r.error = "Energy map idle poll requires dispatch index zero";
        return r;
    }
    const auto dispatch = dispatch_millennium_dos_game_state(game, pointer.checkpoint, memory);
    if (!dispatch.accepted) return dispatch;
    pointer.checkpoint = dispatch.checkpoint;
    return pointer;
}

} // namespace eon
