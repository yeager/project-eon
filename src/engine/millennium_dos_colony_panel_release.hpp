#pragma once

#include "engine/millennium_dos_colony_panel_setup.hpp"

namespace eon {

// $7220 is the return address of F2's final $0b76 call. This service
// waits for both primary buttons (or both keyboard fire keys) to clear.
// The outer $76e9 caller still owns its separate release wait.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_colony_panel_release(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony release requires the owned F2 caller and input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x71ca
        || prior.next_instruction != 0x7220 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x71caU, 0x57U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return out;
    if (byte(0x6f98) != 0x21 || byte(0x6f99) != 0x72 || byte(0x6e98) != 1
        || byte(0xda1e) != 8) return out;
    const auto keyboard = byte(0x07f9);
    if (!keyboard) return out;
    bool held;
    if (*keyboard == 1) {
        const auto first = byte(0x2f36), second = byte(0x2f23);
        if (!first || !second) return out;
        held = *first || *second;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 7) return out;
        held = (mouse->buttons & 3U) != 0;
    }
    out.checkpoint = prior;
    if (!held) {
        out.checkpoint.next_instruction = 0x76e9;
        out.checkpoint.next_target = 0x0b76;
    }
    out.accepted = true; out.error.clear();
    return out;
}

} // namespace eon
