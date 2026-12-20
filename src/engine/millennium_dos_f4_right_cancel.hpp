#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $ba77 tests the low button first. Only the right-only mouse branch
// reaches $ba85, which clears the selection before $bab4 calls $9ebc.
// The ordinary F4 cancel continuation owns the subsequent cursor, sound
// and screen restoration. Keyboard mode produces only the low button.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_f4_right_cancel(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "F4 right cancel requires the owned list and right-only mouse input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.map_function_four || prior.map_navigation
        || prior.f4_draw.call != MillenniumDosF4DrawCall::complete || prior.f4_navigation_active
        || prior.f4_cancel_phase || !prior.f4_saved_segment || prior.next_instruction != 0x760f
        || prior.next_target != 0xba77 || !mouse || mouse->buttons != 2
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    out.error = "F4 right cancel requires owned list source code";
    for (const auto& [start, count] : {std::pair{0xba77U, 0x52U}, {0x09faU, 0x51U},
             {0x9ebcU, 0x12U}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    out.error = "F4 right cancel requires owned list input and selection state";
    const auto selected = byte(0x9726);
    if (byte(0x07f9) != 0 || byte(0x07d9) != 1 || byte(0xda13) != 7 || byte(0xda1e) != 9
        || byte(0x9727) != 0 || !selected || *selected > 38 || byte(0xd0c7) != 0
        || byte(0xd0c8) != 0) return out;
    out.effects = {"millennium-f4-right-cancel-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x9726},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
    out.checkpoint = prior;
    out.checkpoint.f4_cancel_phase = 1;
    out.checkpoint.next_instruction = 0x9ebf;
    out.checkpoint.next_target = 0x0bd7;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
