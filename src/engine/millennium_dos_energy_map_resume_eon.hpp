#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $76ef returns to the $d3d8 call in the main loop. The energy action
// was reached through $7617 -> $76cf, so the caller is still $d3d5.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_energy_map(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy map resume requires the visible cursor and cleared action";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.map_energy_panel
        || prior.energy_phase || prior.energy_number_stage
        || prior.next_instruction != 0x76ef || prior.next_target
        || prior.status_video_segment != 0xa000 || game.size() != 54391) return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    if (byte(0x07d8) != 1 || byte(0x75a9) != 0 || byte(0x75aa) != 0x4e
        || byte(0x75ab) != 0x83 || byte(0xda1e) != 0) return r;
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x76d7U, 0x19U},
             {0x8431U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return r;
    // The existing return service validates the full dispatch code, table,
    // and game hash, and consumes the saved $d3d8 return.
    return return_millennium_dos_status_action(game, prior, memory);
}

} // namespace eon
