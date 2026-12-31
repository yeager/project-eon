#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $76e9 calls $0b76 before showing the cursor at $76ec.
// $0b76 waits for both mouse buttons or both keyboard fire keys.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_map_loop_wait(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map cursor wait requires owned mouse input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto keyboard=byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held;
    if (*keyboard) {
        const auto first=byte(0x2f23), last=byte(0x2f36);
        if (!first || !last) return out;
        held=*first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held=mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (!held) {
        out.checkpoint.next_instruction = 0x76ec;
        out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
