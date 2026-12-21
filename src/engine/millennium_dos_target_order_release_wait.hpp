#pragma once

#include "engine/millennium_dos_target_order_return.hpp"

namespace eon {

// $b26e calls $0b76 before restoring the map cursor. A held input
// retains the call. The release returns to $b271, before $ae28.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_release_wait(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order release requires its owned $b26e call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb26e
        || (prior.next_target && prior.next_target != 0x0b76) || prior.helper_segment
        || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xb26eU, 0x0aU}, {0x0b76U, 0x27U},
             {0xae28U, 0x12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), second = byte(0x2f23);
        if (!first || !second) return out;
        held = *first || *second;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held = mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (held) out.checkpoint.next_target = 0x0b76;
    else {
        out.checkpoint.next_instruction = 0xb271;
        out.checkpoint.next_target = 0;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
