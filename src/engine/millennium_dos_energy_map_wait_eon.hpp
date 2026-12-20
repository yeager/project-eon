#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $8439 jumps to $0bdf, whose RET goes to $76e9. The cursor is
// already visible here, unlike the usual hidden-cursor map wait.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_energy_map_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy map wait requires the owned visible cursor and input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.map_energy_panel
        || prior.energy_phase || prior.energy_number_stage || prior.status_video_segment != 0xa000
        || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}, {0x8431U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x07d8) != 1 || byte(0x75a9) != 0 || byte(0x75aa) != 0x4e
        || byte(0x75ab) != 0x83) return r;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return r;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return r;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return r;
        held = mouse->buttons != 0;
    }
    r.checkpoint = prior;
    if (!held) {
        r.checkpoint.next_instruction = 0x76ec;
        r.checkpoint.next_target = 0x0bdf;
    }
    r.accepted = true;
    r.error.clear();
    return r;
}

} // namespace eon
