#pragma once

#include "engine/millennium_dos_file_panel_cursor_return.hpp"

namespace eon {

// $76ef returns to $d3d8. The next CALL runs the shared status updater,
// which may dispatch a pending selector or return at $d3db. Later map
// iterations also reach $d3d8 with the same active list. CX, the hover
// pointer and cursor visibility do not describe the caller at that point.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_file_panel_status_return(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult rejected;
    rejected.error = "File panel status return requires its owned dispatcher and active list"
        + std::string(" ip=") + std::to_string(prior.next_instruction)
        + " target=" + std::to_string(prior.next_target)
        + " cx=" + std::to_string(prior.cx)
        + " map=" + std::to_string(prior.map_navigation)
        + " list=" + std::to_string(detail::file_panel_input_word(memory, prior.game_segment, 0x75a6).value_or(0xffff));
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.game_segment || prior.map_navigation || prior.next_instruction != 0xd3d8
        || prior.next_target != 0x7bcb
        || detail::file_panel_input_word(memory, prior.game_segment, 0x75a6) != 0x3207
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a8) != 12
        || memory.read_dos_owned_byte(prior.game_segment, 0x75ae) != 0) return rejected;
    return advance_millennium_dos_status_update_idle(game, prior, memory);
}

} // namespace eon
