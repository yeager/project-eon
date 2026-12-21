#pragma once

#include "engine/millennium_dos_target_order_cursor_show.hpp"

namespace eon {

// $0c0a calls $09fa. The mouse branch samples the host cursor within
// the established limits, then $0c0d halves X. Stop before $0c17.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_position(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order position requires the owned mouse cursor and input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xc0a || prior.next_target != 0x9fa
        || prior.ax != 0xa001 || prior.helper_segment || prior.helper_offset || prior.remaining
        || prior.stream_call_depth || !mouse || mouse->buttons > 3 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xc0aU, 0x0dU}, {0x9faU, 0x2aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) {
                out.error = "Target order position code differs at " + std::to_string(start + i); return out;
            }
    out.error = "Target order position limits differ";
    if (byte(0x7d8) != 1 || byte(0x7d9) != 1 || byte(0x7f9) != 0
        || word(0x7e2) != 0 || word(0x7e4) != 0x26e
        || word(0x7e6) != 0x88 || word(0x7e8) != 0xbc) return out;
    const auto x = std::min<std::uint16_t>(mouse->x, 0x26e);
    const auto y = std::clamp<std::uint16_t>(mouse->y, 0x88, 0xbc);
    out.effects = {"millennium-target-order-cursor-position-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x7deU, x}, {0x7e0U, y},
             {0x7daU, static_cast<std::uint16_t>(x / 2U)}, {0x7dcU, y}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xc17;
    out.checkpoint.next_target = 0;
    out.checkpoint.ax = 0;
    out.checkpoint.cx = x / 2U;
    out.checkpoint.dx = y;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
