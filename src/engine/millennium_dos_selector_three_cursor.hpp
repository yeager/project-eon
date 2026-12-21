#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $7b89 calls the same cursor restoration as the other status paths.
// $6bc2 leaves $da09 set. The caller resumes at $7b8c, after the call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_selector_three_cursor_restore(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Selector-three cursor restoration requires the owned $7b89 caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one || prior.status_sprite_restore_phase
        || prior.next_instruction != 0x7b89 || prior.next_target != 0x6bc2 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    if (byte(0xda1d) != 3 || byte(0xda09) != 1 || byte(0x07d8) != 0) return out;
    const auto lo = byte(0xda07), hi = byte(0xda08);
    if (!lo || !hi) return out;
    for (const auto& [start, count] : {std::pair{0x7b89U, 6U}, {0x6bc2U, 0x30U},
             {0x0edbU, 0x0fU}, {0x0eeaU, 0x16U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.status_sprite_restore_phase = 1;
    out.checkpoint.status_sprite_restore_si = prior.si;
    out.checkpoint.si = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    out.checkpoint.ax = static_cast<std::uint16_t>((prior.ax & 0xff00U) | 1U);
    out.checkpoint.next_instruction = 0x6bca;
    out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_selector_three_cursor_restore(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Selector-three cursor return requires the owned $6bea continuation";
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    if (!prior.status_update_dispatch || prior.status_update_selector_one || byte(0xda1d) != 3
        || byte(0xda09) != 1) return out;
    out = finish_millennium_dos_status_sprite_restore(game, prior, memory);
    if (!out.accepted) return out;
    for (unsigned i = 0; i < 6; ++i)
        if (byte(0x7b89U + i) != game[0x7a89U + i]) {
            out.accepted = false; out.error = "Selector-three cursor caller changed"; return out;
        }
    out.checkpoint.status_sprite_restore_phase = 4;
    out.checkpoint.next_instruction = 0x7b8c;
    out.checkpoint.next_target = 0x86c7;
    return out;
}

} // namespace eon
