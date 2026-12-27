#pragma once

#include "engine/millennium_dos_base_status_remaining.hpp"

namespace eon {

// $86b3 returns through the word pushed at $76da. $76e9 waits for
// release, $76ec shows the cursor, and $76ef returns to $d3d8.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_base_status(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base status return requires the owned Moon Base callback";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x85d4 || prior.next_instruction != 0x86b3
        || prior.next_target || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x76cfU, 0x21U}, {0x85d4U, 0x0bU},
             {0x86aaU, 0x0aU}, {0xb76U, 0x27U}, {0xbdfU, 8U}, {0xd3d5U, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x75aa) != 0xd4 || byte(0x75ab) != 0x85 || byte(0x75a8) != 3
        || byte(0x75a6) != 0xcf || byte(0x75a7) != 0x30 || byte(0x07d8) != 0) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x76e9;
    out.checkpoint.next_target = 0x0b76;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
