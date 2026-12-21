#pragma once

#include "engine/millennium_dos_target_order_cursor_video_mode.hpp"

namespace eon {

struct MillenniumDosTargetOrderCursorDestination {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    // $c37 copies AX to DI. Keep that value explicit until the caller owns DI.
    std::uint16_t destination = 0;
};

// Project the $4ef call and $c37/$c39 up to $c3c. The four-plane layout
// in mode 2 uses interleaved rows. Other modes multiply the low byte of DX.
[[nodiscard]] inline MillenniumDosTargetOrderCursorDestination
advance_millennium_dos_target_order_cursor_destination(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosTargetOrderCursorDestination out;
    out.error = "Target order destination requires the owned coordinate conversion";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xc34 || prior.next_target != 0x4ef
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || prior.target_order_cursor_destination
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
    for (const auto& [start, count] : {std::pair{0x4efU, 0x4bU}, {0xc34U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto mode = byte(0xda05);
    const auto x = word(0x7da), y = word(0x7dc);
    if (!mode || *mode < 1 || *mode > 4 || !x || !y || *x > 0x137
        || *y < 0x88 || *y > 0xbc || prior.dx != *y
        || static_cast<std::uint8_t>(prior.cx) != *mode
        || prior.ax != (*x >> (*mode == 3 ? 3 : *mode == 4 ? 2 : 0))) return out;
    const auto offset = *mode == 2
        ? (*y / 4U) * 160U + ((*y & 3U) << 13U) + (*x / 2U)
        : (*y * (*mode == 1 ? 320U : *mode == 4 ? 80U : 40U)) + prior.ax;
    out.destination = static_cast<std::uint16_t>(offset);
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xc3c;
    out.checkpoint.next_target = 0;
    out.checkpoint.ax = out.destination;
    out.checkpoint.target_order_cursor_destination = out.destination;
    out.checkpoint.cx = 0x10;
    out.checkpoint.dx = *mode == 2
        ? static_cast<std::uint16_t>((*y & 3U) << 13U)
        : static_cast<std::uint16_t>((prior.dx & 0xff00U) | *mode);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
