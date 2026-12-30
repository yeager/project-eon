#pragma once

#include "engine/millennium_dos_status_animation_nonzero.hpp"

namespace eon {

// Each input is the acknowledged return of the indicated service
// (next_target == 0). The caller must retain the increment pushed at $a3d7.
// The next service remains pending, including the $4111 zero-duration path.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_status_animation_services(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& returned, const NativeRuntimeMemory& memory,
    std::uint16_t saved_increment) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status animation requires an owned service return and saved increment";
    if (!returned.generation || !returned.game_segment || !returned.eon_owned
        || returned.original_execution_observed || !returned.status_update_dispatch
        || returned.status_callsite == MillenniumDosStatusCallsite::none || returned.next_target
        || returned.remaining || returned.stream_call_depth || saved_increment < 3 || saved_increment > 10
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(returned.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa3d7U, 0x37U}, {0xa3f3U, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda30) != 1 || byte(0xa1a1) != 0) return out;
    out.checkpoint = returned;
    auto& next = out.checkpoint;
    const auto call = [&](std::uint16_t instruction, std::uint16_t target, std::uint16_t ax) {
        next.next_instruction = instruction; next.next_target = target; next.ax = ax;
    };
    switch (returned.next_instruction) {
    case 0xa3de:
        if (returned.status_animation_stage == MillenniumDosStatusAnimationStage::rectangle_returned)
            call(0xa3ea, 0x068a, 0xcf);
        else call(0xa3e4, 0x4d3b, 0x26);
        break;
    case 0xa3e4: call(0xa3ea, 0x068a, 0xcf); break;
    case 0xa3ea: call(0xa3ef, 0x0700, saved_increment); break;
    case 0xa3ef: call(0xa3f2, 0x05ce, returned.ax); break;
    case 0xa3f2: {
        const auto lo = byte(0xa19e), hi = byte(0xa19f);
        if (!lo || !hi) return out;
        const auto duration = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        if (duration < saved_increment) return out;
        const auto remaining = static_cast<std::uint16_t>(duration - saved_increment);
        out.effects = {"millennium-status-animation-subtract-" + std::to_string(returned.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, returned.game_segment, 0xa19e},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, remaining}}};
        if (remaining) call(0xa40c, 0xacfe, saved_increment);
        else call(0xa3fc, 0x4111, saved_increment);
        break;
    }
    default: return out;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
