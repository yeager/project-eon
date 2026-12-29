#pragma once

#include "engine/millennium_dos_secondary_special_render.hpp"

namespace eon {

struct MillenniumDosSecondarySpecialText {
    bool accepted = false;
    std::string error;
    std::vector<std::vector<MillenniumDosInt93EgaPortWrite>> ports;
};

// Execute the four $0666 streams in source order. The caller stages memory
// and commits each returned opaque-text port sequence to its VGA service.
// $832c is reached only after all four terminating LODSBs.
[[nodiscard]] inline MillenniumDosSecondarySpecialText render_millennium_dos_secondary_special_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::uint16_t bank_segment, std::uint16_t driver_segment) {
    MillenniumDosSecondarySpecialText out;
    out.error = "Secondary special text requires the owned $8318 return";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned || !sequence.map_navigation
        || !sequence.secondary_special_active || sequence.original_execution_observed
        || sequence.next_instruction != 0x8318 || sequence.next_target
        || vga.generation != sequence.generation) return out;
    const auto cs = sequence.game_segment;
    const auto dx = memory.read_dos_owned_byte(cs, 0xda2e);
    const bool resource_warning = sequence.cx == 0x8233 && (sequence.dx == 0x109 || sequence.dx == 0x183);
    if (!dx || (*dx != 0x62 && *dx != 0x5f && !(resource_warning && *dx <= 45)
        && !(sequence.secondary_assignment_warning_active && *dx >= 8 && *dx < 46))) return out;
    MillenniumDosSecondarySpecialBranch branch;
    branch.accepted = true; branch.target = 0x830f; branch.next_instruction = 0x9fa6;
    branch.dx = *dx; branch.ax = *dx == 0x62 ? 0x6f : 0x5e;
    if (sequence.secondary_assignment_warning_active) {
        branch.next_instruction = 0xa067;
        branch.ax = sequence.secondary_assignment_message;
        if (branch.ax != 0x16b && branch.ax != 0x16d && branch.ax != 0x16f) return out;
    }
    if (resource_warning) {
        branch.next_instruction = 0x76e9; branch.ax = sequence.dx;
    }
    const auto dialog = plan_millennium_dos_secondary_special_dialog(
        game, bank, memory, cs, bank_segment, branch);
    if (!dialog.accepted) { out.error = "Secondary special text bank is detached"; return out; }
    for (unsigned stream = 0; stream < 4; ++stream) {
        const auto begin = begin_millennium_dos_secondary_special_stream(game, memory, cs, dialog, stream);
        if (!begin || !memory.apply(*begin).accepted) { out.error = "Secondary special text call is detached"; return out; }
        auto offset = dialog.offsets[stream];
        const unsigned end = static_cast<unsigned>(offset) + dialog.sizes[stream];
        bool complete = false;
        for (unsigned step = 0; step < 128 && offset < end; ++step) {
            const auto glyph = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
                cs, bank_segment, driver_segment, dialog.indices[stream], offset,
                false, false, 0, false, false, false, false, true);
            if (!glyph.accepted || glyph.next_offset <= offset || glyph.next_offset > end) {
                out.error = glyph.error.empty() ? "Secondary special text step is detached" : glyph.error;
                return out;
            }
            if (!glyph.effects.effects.empty() && !memory.apply(glyph.effects).accepted) {
                out.error = "Secondary special text effects were rejected"; return out;
            }
            if (!glyph.ports.empty()) out.ports.push_back(glyph.ports);
            offset = glyph.next_offset;
            if (glyph.complete) { complete = offset == end; break; }
        }
        if (!complete) { out.error = "Secondary special text terminator is detached"; return out; }
        NativeRuntimeEffectBatch returned{"secondary-special-text-return-" + std::to_string(stream)
            + "-" + std::to_string(memory.revision()), true, {}};
        for (const auto& [at, value] : {std::pair{0x05caU, offset}, {0x05ccU, bank_segment}})
            returned.effects.push_back({returned.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, value});
        if (!memory.apply(returned).accepted) { out.error = "Secondary special text return was rejected"; return out; }
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
