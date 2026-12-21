#pragma once

#include "engine/millennium_dos_target_order_cursor_mcga.hpp"

namespace eon {

// $bdf saves DS, SI, ES and DI. The checkpoint retains the represented SI
// while the original stack address and other saved registers remain unknown.
// The RET at $c8a consumes $b274's frame. $b277 is a further RET.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_target_order_cursor_mcga(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order cursor return requires its owned $b274 frame";
    if (!prior.generation || !prior.game_segment || !prior.target_order_cursor_saved_si
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xc86 || prior.next_target || prior.si != 0x96a
        || prior.cx || prior.dx || !prior.target_order_cursor_destination
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xc86U, 5U}, {0xb274U, 4U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xb277;
    out.checkpoint.si = *prior.target_order_cursor_saved_si;
    out.checkpoint.target_order_cursor_saved_si.reset();
    out.checkpoint.target_order_cursor_destination.reset();
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
