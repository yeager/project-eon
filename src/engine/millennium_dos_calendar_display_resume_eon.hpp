#pragma once

#include "engine/millennium_dos_calendar_display_return_eon.hpp"

namespace eon {

// Bounded $a337 inactive branch after a calendar display. The status
// renderer's acknowledgements have already been committed. Animation,
// active records and further drawing retain their existing separate paths.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_calendar_display(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Calendar display resume requires the owned inactive status branch";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.calendar_display_active
        || !sequence.status_update_dispatch || sequence.next_instruction != 0x7bf6
        || sequence.next_target != 0xa337 || game.size() != 54391 || to_hex(sha256(game)) !=
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at));
    };
    if (sequence.status_callsite == MillenniumDosStatusCallsite::none) return out;
    const unsigned caller = sequence.status_callsite == MillenniumDosStatusCallsite::map_loop ? 0x73ccU : 0xd3d8U;
    for (const auto& [start, count] : {std::pair{0xa337U, 0x0aU}, {0xa370U, 7U},
             {0xa386U, 0x0fU}, {0x7bf6U, 4U}, {caller, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0x40f7), hi = byte(0x40f8);
    if (byte(0xda1b) != 0 || byte(0xda03) != 0 || byte(0xda1d) != 0
        || byte(0xa1a0) != 0 || byte(0xda30) != 0 || !lo || !hi || *hi || *lo >= 10)
        return out;
    // $a386 loads AX and returns immediately below 10. $7bf9 then
    // returns to the caller of $7bcb. No memory writes occur on this path.
    out.checkpoint = sequence;
    out.checkpoint.status_update_dispatch = false;
    out.checkpoint.status_update_selector_one = false;
    out.checkpoint.status_callsite = MillenniumDosStatusCallsite::none;
    out.checkpoint.ax = *lo;
    out.checkpoint.next_instruction = caller == 0x73cc ? 0x73cf : 0xd3db;
    out.checkpoint.next_target = caller == 0x73cc ? 0xa2a0 : 0x0f05;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
