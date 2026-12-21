#pragma once

#include "engine/millennium_dos_target_order_cursor_position.hpp"

namespace eon {

// $c17 copies the halved cursor X to AX. The video mode selects the
// number of shifts before the separate $4ef coordinate conversion.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_video_mode(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order video conversion requires the owned cursor position";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xc17 || prior.next_target
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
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
    for (unsigned i = 0; i < 0x1d; ++i)
        if (byte(0xc17 + i) != game[0xb17 + i]) return out;
    const auto mode = byte(0xda05);
    if (!mode || *mode < 1 || *mode > 4 || word(0x7da) != prior.cx
        || word(0x7dc) != prior.dx || prior.cx > 0x137
        || prior.dx < 0x88 || prior.dx > 0xbc) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xc34;
    out.checkpoint.next_target = 0x4ef;
    out.checkpoint.ax = static_cast<std::uint16_t>(prior.cx >> (*mode == 3 ? 3 : *mode == 4 ? 2 : 0));
    out.checkpoint.cx = static_cast<std::uint16_t>((prior.cx & 0xff00U) | *mode);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
