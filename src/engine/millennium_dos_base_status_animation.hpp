#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $8603 calls $a1a8. The animation guard selects the first GX call.
// This only owns the call boundary; the GX operation has not executed.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_base_status_animation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base status animation requires the owned status fields return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x85d4 || prior.next_instruction != 0x8603
        || prior.next_target || prior.ax > 1 || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0x8603U, 3U}, {0xa1a2U, 0x29U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda30) != prior.ax) return out;
    bool animate = false;
    if (prior.ax) {
        const auto lo = byte(0xa19e), hi = byte(0xa19f);
        if (!lo || !hi) return out;
        animate = *lo != 0 || *hi != 0;
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = animate ? 0xa1bf : 0xa1cb;
    out.checkpoint.next_target = 0x5b1f;
    out.checkpoint.ax = animate ? 0x6c : 0x8b;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
