#pragma once

#include "engine/millennium_dos_research_panel_body.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $801f branches to $809a when the second panel slot has no project.
// The ordinary Research body handles the following $80b1 service return.
// Keep this case separate from the active-project animation path.
[[nodiscard]] inline MillenniumDosResearchPanelBodyCall
advance_millennium_dos_secondary_assignment_empty_status(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosResearchPanelBodyCall out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_research_panel || prior.next_instruction != 0x809a
        || prior.next_target || prior.ax || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x809aU, 0x17U}, {0x80b1U, 4U}, {0x7c20U, 0x0cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda20) != 0xcc || byte(0xda21) != 0x12 || byte(0xda13) != 0
        || byte(0x1302) != 0 || byte(0x1303) != 0 || byte(0x1306) != 0) return out;
    out.effects = {"millennium-secondary-empty-status-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x7c13},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x1715},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x7c16},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x0c}}};
    out.target = 0x05e9; out.argument = 0x7c12; out.return_instruction = 0x80b1;
    out.accepted = true;
    return out;
}

} // namespace eon
