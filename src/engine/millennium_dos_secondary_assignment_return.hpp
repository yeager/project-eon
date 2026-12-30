#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_energy_calculation.hpp"
#include "engine/millennium_dos_energy_source_calculation.hpp"
#include "engine/millennium_dos_secondary_assignment_route.hpp"

namespace eon {

// $a04b jumps to $7fcd after the three assignment stores. The panel's
// $7fcd cursor hide and $7fd0 drawing are shared with the Research panel.
// The $bd7 cursor service and subsequent $7fd0 panel drawing remain separate.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_secondary_assignment_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceResult& assignment,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Secondary assignment return requires its committed owned stores";
    const auto& prior = assignment.checkpoint;
    if (!assignment.accepted || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.secondary_list_active
        || prior.next_instruction != 0x7fcd || prior.next_target
        || prior.ax < 8 || prior.ax >= 46 || !memory.read_dos_owned_byte(prior.game_segment, 0xdb03))
        return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment,
        static_cast<std::uint16_t>(at)); };
    const auto kind = byte(0xdb02), subtype = byte(0xdb03);
    if (byte(0xdb00) != prior.ax || byte(0xdb01) != 0 || !kind || !*kind || !subtype || *subtype > 7
        || byte(0xda20) != 0xcc
        || byte(0xda21) != 0x12) return out;
    if (game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 9; ++i)
        if (byte(0x7fcdU + i) != game[0x7ecdU + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.secondary_list_active = false;
    out.checkpoint.secondary_assignment_return_active = true;
    out.checkpoint.map_research_panel = true;
    out.checkpoint.remaining = 0;
    out.checkpoint.next_instruction = 0x7fd0;
    out.checkpoint.next_target = 0x0bd7;
    out.accepted = true;
    out.error.clear();
    return out;
}

// After the $7fcd cursor hide returns, $7fd0 calls $863c, then
// $7fd3 requests the row-seven outline. The existing source-zero
// energy planner owns the status writes; drawing remains a host service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_secondary_assignment_status(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::uint16_t returned_target) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Secondary status requires the owned cursor-hide return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_research_panel || !prior.secondary_assignment_return_active
        || prior.secondary_list_active
        || prior.next_instruction != 0x7fd0 || prior.next_target != 0xbd7 || returned_target != 0xbd7) return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment,
        static_cast<std::uint16_t>(at)); };
    if (game.size() != 54391) return out;
    for (unsigned i = 0; i < 9; ++i)
        if (byte(0x7fd0U + i) != game[0x7ed0U + i]) return out;
    const auto source = memory.read_dos_owned_byte(prior.game_segment, 0x12e5);
    if (!source) return out;
    const auto calculation = *source
        ? plan_millennium_dos_energy_source_calculation(game, memory, prior.game_segment, 0x863c)
        : plan_millennium_dos_energy_calculation(game, memory, prior.game_segment, 0x863c);
    if (!calculation.accepted) { out.error = calculation.error; return out; }
    out.effects = {"millennium-secondary-assignment-status-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& write : calculation.writes)
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, write.offset},
            write.word ? MemoryTransferElementWidth::word : MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, write.value});
    out.checkpoint = prior;
    out.checkpoint.secondary_assignment_return_active = false;
    out.checkpoint.next_instruction = 0x7fd9;
    out.checkpoint.next_target = 0x4c89;
    out.checkpoint.ax = 7;
    out.checkpoint.remaining = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
