#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $7f6a waits for release, $7f6d clears the hover label, and $7f72
// tail-jumps to $0bdf. Cursor drawing remains a separate owned operation.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_analysis_return_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Analysis return requires owned $7f6a input and cursor state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_analysis_panel || !prior.map_navigation
        || !((prior.analysis_phase == 8 && prior.next_instruction == 0x7f6a && !prior.next_target)
            || (prior.analysis_phase == 10 && prior.next_instruction == 0x76e9 && prior.next_target == 0x0b76))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x7f6aU, 11U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}, {0x76e9U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto visible = byte(0x07d8), keyboard = byte(0x07f9);
    if (!visible || *visible > 1 || (prior.analysis_phase == 10 && *visible != 1)
        || byte(0x0107) != 0 || byte(0x0108) != 0xa0 || !keyboard || *keyboard > 1) return out;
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
    if (!held) {
        if (prior.analysis_phase == 8) {
            out.effects = {"millennium-analysis-release-" + std::to_string(memory.revision()), true, {{
                1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
            out.checkpoint.analysis_phase = 9;
            out.checkpoint.status_video_segment = 0xa000;
            out.checkpoint.next_instruction = 0x7f72;
        } else {
            out.checkpoint.analysis_phase = 11;
            out.checkpoint.next_instruction = 0x76ec;
        }
        out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
