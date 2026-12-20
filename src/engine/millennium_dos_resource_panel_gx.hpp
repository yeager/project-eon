#pragma once

#include "engine/millennium_dos_resource_panel_plan.hpp"

namespace eon {

// The cursor is hidden by the dispatch before $8180. The source then
// installs the resource table and calls $5b1f with index $0d.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_resource_panel(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> gx, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Resource entry requires the owned hidden-cursor dispatch";
    if (prior.map_navigation || prior.map_resource_panel) return r;
    const auto plan = plan_millennium_dos_resource_panel(game, bank, gx, memory, prior);
    if (!plan.accepted) { r.error = plan.error; return r; }
    r.effects = {"millennium-resource-entry-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 3},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x30e7}}};
    r.checkpoint = prior;
    r.checkpoint.map_navigation = r.checkpoint.map_resource_panel = true;
    r.checkpoint.resource_phase = r.checkpoint.resource_row = r.checkpoint.resource_stage = 0;
    r.checkpoint.resource_glyph = r.checkpoint.resource_format = r.checkpoint.resource_foreground = 0;
    r.checkpoint.resource_drawn = {}; r.checkpoint.resource_background = {};
    r.checkpoint.next_instruction = 0x819c; r.checkpoint.next_target = 0x5b1f; r.checkpoint.ax = 0x0d;
    r.accepted = true; r.error.clear(); return r;
}

// The return is separate from the GX copy and its optional video service.
// The second graphic is selected only by the owned record byte at +$2b.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult return_millennium_dos_resource_gx(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> gx, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const MillenniumDosPostGxEgaReturnCheckpoint& ega,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Resource GX return requires the owned EGA copy and caller";
    const bool first = prior.next_instruction == 0x819c && prior.ax == 0x0d;
    const bool second = prior.next_instruction == 0x81a7 && prior.ax == 0x70;
    if (!prior.map_resource_panel || prior.resource_phase || prior.next_target != 0x5b1f
        || (!first && !second) || ega.generation != prior.generation || ega.game_segment != prior.game_segment
        || !ega.eon_owned || ega.original_execution_observed || ega.ax != 1
        || ega.value_changed != (ega.ax != ega.previous_value)
        || (ega.value_changed ? (ega.next_instruction != 0xd52c || !video || !video->eon_owned
                || video->original_interrupt_observed || video->generation != prior.generation
                || video->game_segment != prior.game_segment || !video->driver_segment
                || video->returned_ax != 0x34 || video->next_address != 0xd52b || video->driver_boundary)
            : (ega.next_instruction != 0x5b94 || video))) return r;
    const auto plan = plan_millennium_dos_resource_panel(game, bank, gx, memory, prior);
    if (!plan.accepted || (second && !plan.second_graphic)) return r;
    r.checkpoint = prior;
    if (first && plan.second_graphic) {
        r.checkpoint.next_instruction = 0x81a7; r.checkpoint.next_target = 0x5b1f; r.checkpoint.ax = 0x70;
    } else {
        r.checkpoint.resource_phase = 1;
        r.checkpoint.next_instruction = 0x81b4; r.checkpoint.next_target = 0x7c2c;
    }
    r.accepted = true; r.error.clear(); return r;
}

} // namespace eon
