#pragma once

#include "engine/millennium_dos_target_order_cursor_bounds.hpp"

namespace eon {

// $b274 calls $0bdf after the cursor bounds return. With the cursor
// hidden, $0bf9 toggles it and $0c0a calls the mouse-position service.
// The saved registers and that service's return remain outstanding.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_show(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order cursor show requires the owned hidden cursor";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb274 || prior.next_target
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || prior.target_order_cursor_saved_si || prior.target_order_cursor_destination
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb274U, 4U}, {0x0bdfU, 0x2eU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto segment = word(0x107), source = word(0x7d6);
    if (byte(0x7d8) != 0 || !segment || *segment != 0xa000 || !source
        || word(0x7e2) != 0 || word(0x7e4) != 0x26e
        || word(0x7e6) != 0x88 || word(0x7e8) != 0xbc) return out;
    out.effects = {"millennium-target-order-cursor-show-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x7d8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    out.checkpoint = prior;
    out.checkpoint.target_order_cursor_saved_si = prior.si;
    out.checkpoint.next_instruction = 0xc0a;
    out.checkpoint.next_target = 0x09fa;
    out.checkpoint.ax = 0xa001;
    out.checkpoint.si = *source;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
