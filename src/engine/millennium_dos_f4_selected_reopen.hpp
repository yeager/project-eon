#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $baae calls $ba5e again after the selected-record screen has been
// restored and the button released. The next $4d2c must save that screen
// again before the existing list-drawing path can run.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_f4_selected_reopen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "F4 reopen requires the owned $baae return and restored screen";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.f4_cancel_phase != 12
        || sequence.next_instruction != 0xbaae || sequence.next_target != 0xba5e
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xba5eU, 0x19U}, {0xbaa5U, 15U}, {0x4d2cU, 10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0xda05) != 4 || byte(0xda13) != 7 || byte(0xda1e) != 9 || byte(0x07d8) != 0
        || !sequence.f4_saved_segment) return out;
    out.checkpoint = sequence;
    auto& next = out.checkpoint;
    next.f4_cancel_phase = 0;
    next.f4_text_call = next.f4_text_line = 0;
    next.f4_text_drawn = {}; next.f4_text_indices = {}; next.f4_text_offsets = {};
    next.f4_text_bank = 0;
    next.map_function_four = true; next.map_navigation = true;
    next.ax = 5; next.next_instruction = 0xba61; next.next_target = 0x4d2c;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
