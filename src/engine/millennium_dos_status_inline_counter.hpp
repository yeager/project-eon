#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $a386 runs after the decimal formatter. Admit only the local counter
// instructions; leave the animation-five body and text service as calls.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_status_inline_counter(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status counter requires owned $a386 caller and code";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.next_instruction != 0xa386 || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa386U, 0x31U}, {0xa367U, 1U}, {0xa383U, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0x40f7), hi = byte(0x40f8);
    if (!lo || !hi) return out;
    const auto counter = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xa367;
    out.checkpoint.next_target = 0;
    out.checkpoint.ax = counter;
    out.effects = {"millennium-inline-status-counter-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    if (counter >= 10) {
        const auto animation = byte(0xa1a1);
        if (!animation) return out;
        out.effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x40f7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0});
        out.checkpoint.ax = static_cast<std::uint16_t>(*hi << 8U | *animation);
        if (*animation == 5) {
            out.checkpoint.next_instruction = 0xa3b7;
        } else if (*animation) {
            const auto next = static_cast<std::uint8_t>(*animation + 1U);
            out.effects.effects.push_back({2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xa1a1},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, next});
            out.checkpoint.ax = static_cast<std::uint16_t>(0xc9U + (next & 15U));
            const auto busy = byte(0xda30);
            if (!busy) return out;
            if (*busy) {
                out.checkpoint.next_instruction = 0xa3b6;
                out.checkpoint.next_target = 0x0666;
            }
        }
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
