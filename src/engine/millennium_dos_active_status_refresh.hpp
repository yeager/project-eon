#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $a355 calls $acfe to remove the animated marker. Its zero flag
// returns immediately. A visible marker needs the separate GX service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_active_status_bounds(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Active status marker requires owned hidden cursor and marker";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.next_instruction != 0xa358 || prior.next_target != 0xacfe
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xa34fU, 0x19U}, {0xacfeU, 8U}, {0xa248U, 0x57U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    if (memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0xabc4) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0xda30) != 1) return out;
    const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0xda20);
    const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0xda21);
    if (!lo || !hi || static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U)) > 0xffe5U) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xa35b;
    out.checkpoint.next_target = 0xa248;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
