#pragma once

#include "engine/millennium_dos_file_panel_input.hpp"

namespace eon {

// $744d only waits for release. Subsequent $7610 iterations update the
// hovered record at $7677 and dispatch its saved callback on a left press.
// The dispatcher pushes $76e9 before entering the callback through $76e8.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_file_panel_selection(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult rejected;
    rejected.error = "File panel selection requires the owned twelve-record hit list";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0x760f
        || prior.next_target != 0x7610 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return rejected;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    if (detail::file_panel_input_word(memory, prior.game_segment, 0x75a6) != 0x3207
        || byte(0x75a8) != 12 || byte(0x75ae) != 0) return rejected;
    for (unsigned i = 0; i < 0x60; ++i)
        if (byte(0x3207U + i) != game[0x3107U + i]) return rejected;
    auto step = advance_millennium_dos_map_input_idle(game, prior, memory, mouse);
    if (!step.accepted || step.checkpoint.next_instruction != 0x76dc
        || (step.checkpoint.cx != 0x7511 && step.checkpoint.cx != 0x7519)) return step;

    // The press uses the previously selected callback, even when the
    // physical pointer has since moved. Validate its saved action and
    // context against the original hit record before admitting the call.
    const auto action = byte(0x75a9), slot = byte(0xda13);
    const bool load = step.checkpoint.cx == 0x7519;
    if (!action || !slot || *slot < 1 || *slot > 4
        || *action != (load ? 0xf2U : 0xf6U) + *slot) return rejected;
    const unsigned record = (load ? 0x321fU : 0x323fU) + (*slot - 1U) * 8U;
    if (byte(record + 4U) != *action || byte(record + 5U) != *slot
        || detail::file_panel_input_word(memory, prior.game_segment, record + 6U) != step.checkpoint.cx)
        return rejected;
    // map_navigation denotes the pending $76cf callback continuation.
    // The file panel's initial cursor return has already cleared it.
    step.checkpoint.map_navigation = true;
    return step;
}

} // namespace eon
