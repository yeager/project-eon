#pragma once

#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

// Resume only after the driver comparison and, when needed, its video
// dispatch have completed. The next text or mouse drawing call is pending.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_base_status_gx(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base status continuation requires its completed EGA GX return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x85d4 || prior.next_target != 0x5b1f
        || !((prior.next_instruction == 0xa1cb && prior.ax == 0x8b)
            || (prior.next_instruction == 0xa1bf && prior.ax == 0x6c))
        || prior.remaining || prior.stream_call_depth
        || returned.generation != prior.generation || returned.game_segment != prior.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || (returned.value_changed ? (returned.next_instruction != 0xd52c
                || returned.ax < 1 || returned.ax > 3 || returned.ax == returned.previous_value
                || !video || !video->eon_owned || video->original_interrupt_observed
                || video->generation != prior.generation || video->game_segment != prior.game_segment
                || !video->driver_segment || video->driver_boundary || video->returned_ax != 0x34
                || video->next_address != 0xd52b)
            : (returned.next_instruction != 0x5b94 || returned.ax != 3 || returned.previous_value != 3 || video))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0xa1a2U, 0x2fU}, {0x8603U, 0x33U}, {0x0b1bU, 0x25U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto busy = byte(0xda30);
    if (!busy || *busy > 1 || (prior.ax == 0x6c && *busy != 1)) return out;
    if (*busy) {
        const auto lo = byte(0xa19e), hi = byte(0xa19f);
        if (!lo || !hi || ((prior.ax == 0x6c) != (*lo != 0 || *hi != 0))) return out;
    }
    out.checkpoint = prior;
    if (prior.ax == 0x8b) {
        // $a1cb loads the indexed text selector, then calls $068a.
        out.checkpoint.ax = 0x17d;
        out.checkpoint.next_instruction = 0xa1d1;
        out.checkpoint.next_target = 0x068a;
    } else {
        // $a1bf stores 2 and returns to $8606. Its nonzero branch
        // requests the first mouse graphics operation at $8616.
        out.effects = {"millennium-base-status-animation-return-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda30}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 2}}};
        out.checkpoint.ax = 0x107; out.checkpoint.dx = 0xb6;
        out.checkpoint.next_instruction = 0x8619; out.checkpoint.next_target = 0x0b2b;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
