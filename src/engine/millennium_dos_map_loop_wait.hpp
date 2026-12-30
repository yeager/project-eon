#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $76e9 calls $0b76 before showing the cursor at $76ec.
// The mouse branch waits for both low button bits to clear.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_map_loop_wait(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map cursor wait requires owned mouse input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || prior.remaining || prior.stream_call_depth || !mouse || mouse->buttons > 3
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    if (memory.read_dos_owned_byte(prior.game_segment, 0x07f9) != 0) return out;
    out.checkpoint = prior;
    if (!mouse->buttons) {
        out.checkpoint.next_instruction = 0x76ec;
        out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
