#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// The panel returns to the map with its callback still installed. Wait for
// release before allowing the next map dispatch.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_research_panel_map_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research panel map wait lacks owned input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_research_panel || prior.next_instruction != 0x76e9
        || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        out.error = "Research panel map wait has detached caller"; return out;
    }
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}, {0x8142U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                out.error = "Research panel map wait code differs at " + std::to_string(start + i); return out;
            }
    // $8142 clears the action byte. Neither $76e9 nor $0b76 reads
    // the callback pointer at $75aa. It can retain a different value
    // after a nested panel, and is checked when dispatch actually uses it.
    const auto action = byte(0x75a9);
    if (action != 0) {
        out.error = "Research panel map wait requires the cleared action byte, got "
            + (action ? std::to_string(*action) : std::string("unowned")); return out;
    }
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) { out.error = "Research panel map wait lacks keyboard mode"; return out; }
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) { out.error = "Research panel map wait lacks keyboard keys"; return out; }
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) {
            out.error = "Research panel map wait lacks mouse input"; return out;
        }
        held = mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (!held) {
        out.checkpoint.next_instruction = 0x76ec;
        out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
