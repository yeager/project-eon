#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $a453 calls $ad4c for the second animation phase. The caller's
// $a45b reload makes the callee's final AX immaterial to this checkpoint.
// The active status renderer and its input services remain separate.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_status_animation_step(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status animation requires the owned second-phase caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.next_instruction != 0xa456 || prior.next_target != 0xad4c
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa337U, 0x31U}, {0xa370U, 0x16U},
             {0xa43eU, 0x26U}, {0xa553U, 0x47U}, {0xad4cU, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto phase = byte(0x40f9), high = byte(0x40fa), animation = byte(0xa1a1);
    const auto lo = byte(0xa6c0), hi = byte(0xa6c1);
    // $a43e tests AH, then dispatches only AL == 2 to $ad4c.
    // Its initial animation test returns immediately if $a1a1 is nonzero.
    const auto busy = byte(0xda30);
    if (phase != 2 || !high || !*high || !animation || !lo || !hi
        || !busy || !*busy || byte(0xa1a0) != 0) return out;
    out.effects = {"millennium-status-animation-step-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    if (!*animation) {
        const auto cx = static_cast<std::uint16_t>((*lo | (static_cast<unsigned>(*hi) << 8U)) + 2U);
        put(0xa6c0, W::word, cx);
        if (cx >= 0x60) {
            put(0xa1a0, W::byte, 1);
        } else {
            const unsigned cl = cx & 0xffU;
            put(0xabda, W::word, static_cast<std::uint16_t>(0x60U + ((0xa4U * cl) >> 8U)));
            put(0xabd8, W::word, static_cast<std::uint16_t>(0x34U + ((0x7bU * cl) >> 8U)));
        }
    }
    // $a45b reloads the phase, clears AH and writes the word back.
    put(0x40f9, W::word, *phase);
    out.checkpoint = prior;
    out.checkpoint.ax = *phase;
    out.checkpoint.next_instruction = 0xa37a;
    out.checkpoint.next_target = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
