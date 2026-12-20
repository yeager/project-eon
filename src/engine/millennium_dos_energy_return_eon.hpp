#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $8431 is reachable only after the separate $842e -> $d0c9 sound
// service has returned. This helper does not synthesize that return.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_energy_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Energy return requires the owned post-sound caller and input state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_energy_panel
        || prior.next_instruction != 0x8431 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x842bU, 0x11U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    if (byte(0x07d8) != 0 || byte(0x0107) != 0 || byte(0x0108) != 0xa0) return result;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return result;
    bool held = false;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return result;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
        held = mouse->buttons != 0;
    }
    result.checkpoint = prior;
    if (!held) {
        // $8434 clears the selected action; $8439 tail-calls cursor show.
        // The map's saved return is $76e9, reached after cursor show returns.
        result.effects = {"millennium-energy-return-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        result.checkpoint.next_instruction = 0x8439;
        result.checkpoint.next_target = 0x0bdf;
        result.checkpoint.status_video_segment = 0xa000;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

} // namespace eon
