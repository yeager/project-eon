#pragma once

#include "engine/millennium_dos_energy_sound_return_eon.hpp"

namespace eon {

// $7fca calls $d0c9 with AX=$0106. The saved word selects SIBM slot 1,
// effect 6. Enabled sound must pass through the display retrace first.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_research_panel_live_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research panel sound requires the owned $7fcd call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_research_panel || prior.next_instruction != 0x7fcd
        || prior.next_target != 0xd0c9 || prior.ax != 0x106 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        out.error += " generation=" + std::to_string(prior.generation)
            + " segment=" + std::to_string(prior.game_segment) + " owned=" + std::to_string(prior.eon_owned)
            + " observed=" + std::to_string(prior.original_execution_observed)
            + " navigation=" + std::to_string(prior.map_navigation)
            + " panel=" + std::to_string(prior.map_research_panel)
            + " ip=" + std::to_string(prior.next_instruction) + " target=" + std::to_string(prior.next_target)
            + " ax=" + std::to_string(prior.ax) + " size=" + std::to_string(game.size());
        return out;
    }
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x7fc7U, 0x11U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                out.error = "Research panel sound source differs at " + std::to_string(start + i);
                return out;
            }
    const auto enabled = byte(0x0121);
    if (!enabled || byte(0x07d8) != 0 || !byte(0xd0c7) || !byte(0xd0c8)) {
        out.error = "Research panel sound lacks owned enable, cursor or saved word";
        return out;
    }
    out.effects = {"millennium-research-panel-sound-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x106}}};
    out.checkpoint = prior;
    out.checkpoint.next_instruction = *enabled ? 0x7fd0 : 0x0129;
    out.checkpoint.next_target = *enabled ? 0x0bd7 : 0x91;
    out.checkpoint.ax = *enabled ? 0x106 : 0x13;
    out.accepted = true;
    out.error.clear();
    return out;
}

// The common retrace and SIBM return helpers accept research_panel=true.
// They require the actual driver, owned display state and matching completed
// voice when slot 1 is active. The resulting $7fd0/$0bd7 is still a call.

} // namespace eon
