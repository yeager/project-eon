#pragma once

#include "engine/millennium_dos_target_order_cursor_show.hpp"

namespace eon {

// $0c0a calls $09fa; $0c0d then halves X. Stop before $0c17.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_position(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order position requires the owned mouse cursor and input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xc0a || prior.next_target != 0x9fa
        || prior.ax != 0xa001 || prior.helper_segment || prior.helper_offset || prior.remaining
        || prior.stream_call_depth || game.size() != 54391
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
    if (byte(0x7d8) != 1 || byte(0x7d9) != 1
        || word(0x7e2) != 0 || word(0x7e4) != 0x26e
        || word(0x7e6) != 0x88 || word(0x7e8) != 0xbc) return out;
    const auto keyboard = byte(0x7f9);
    if (!keyboard || *keyboard > 1 || (!*keyboard && (!mouse || mouse->buttons > 3))) return out;
    out.effects = {"millennium-target-order-cursor-position-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    std::uint16_t x, y;
    if (*keyboard) {
        const auto repeat = word(0x9f0), old_x = word(0x7de), old_y = word(0x7e0);
        const auto flags = byte(0x41aa);
        if (!repeat || !old_x || !old_y || !flags) return out;
        x = *old_x; y = *old_y;
        if (!*repeat) {
            unsigned directions = 0;
            for (unsigned i = 0; i < 13; ++i) {
                const auto key = byte(0x2f31U + i), mask = byte(0x7ecU + i);
                if (!key || !mask) return out;
                if (*key) directions |= *mask;
            }
            if (directions & 1U) --y;
            if (directions & 2U) ++y;
            if ((directions & 4U) && x) --x;
            if (directions & 8U) ++x;
            x = std::clamp<std::uint16_t>(x, 0, 0x26e);
            y = std::clamp<std::uint16_t>(y, 0x88, 0xbc);
            put(0x7de, x); put(0x7e0, y);
        }
        put(0x9f0, *repeat ? static_cast<std::uint16_t>(*repeat - 1U) : ((*flags & 3U) ? 0 : 4));
    } else {
        x = std::min<std::uint16_t>(mouse->x, 0x26e);
        y = std::clamp<std::uint16_t>(mouse->y, 0x88, 0xbc);
        put(0x7de, x); put(0x7e0, y);
    }
    put(0x7da, x / 2U); put(0x7dc, y);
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
