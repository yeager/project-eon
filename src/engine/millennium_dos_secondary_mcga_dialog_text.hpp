#pragma once

#include "engine/millennium_dos_secondary_mcga_stream.hpp"
#include "engine/millennium_dos_secondary_special_rectangle.hpp"

namespace eon {

// $8318–$832c prints four independently terminated $0666 streams. Stage
// all effects privately so a detached later stream cannot publish a partial dialog.
[[nodiscard]] inline MillenniumDosSecondaryMcgaStream render_millennium_dos_secondary_mcga_dialog_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::uint16_t bs, std::uint16_t ds, std::uint16_t message) {
    MillenniumDosSecondaryMcgaStream out;
    out.error = "MCGA dialog requires the owned $8318 caller and message";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || !sequence.map_navigation || !sequence.secondary_special_active || sequence.original_execution_observed
        || sequence.next_instruction != 0x8318 || sequence.next_target || vga.generation != sequence.generation)
        return out;
    const auto category = initial.read_dos_owned_byte(sequence.game_segment, 0xda2e);
    if (!category || !initial.read_dos_owned_byte(sequence.game_segment, 0xda2f)
        || initial.read_dos_owned_byte(sequence.game_segment, 0xda2f) != 0) return out;
    MillenniumDosSecondarySpecialBranch branch;
    branch.accepted = true; branch.target = 0x830f; branch.dx = *category;
    if (sequence.secondary_assignment_warning_active) {
        if (*category < 8 || *category >= 46 || message != sequence.secondary_assignment_message
            || (message != 0x16b && message != 0x16d && message != 0x16f)) return out;
        branch.next_instruction = 0xa067; branch.ax = message;
    } else {
        if ((*category != 0x62 && *category != 0x5f) || message != (*category == 0x62 ? 0x6f : 0x5e)) return out;
        branch.next_instruction = 0x9fa6; branch.ax = message;
    }
    const auto dialog = plan_millennium_dos_secondary_special_dialog(game, bank, initial, sequence.game_segment, bs, branch);
    if (!dialog.accepted) { out.error = "MCGA dialog source is detached"; return out; }
    auto memory = initial;
    std::map<NativeRuntimeLocation, std::uint8_t> writes;
    const auto append = [&](const NativeRuntimeEffectBatch& effects) {
        if (!effects.effects.empty() && !memory.apply(effects).accepted) return false;
        for (const auto& effect : effects.effects) {
            const unsigned size = effect.width == MemoryTransferElementWidth::word ? 2U : 1U;
            for (unsigned i = 0; i < size; ++i) {
                auto location = effect.location; location.offset += i;
                writes[location] = static_cast<std::uint8_t>(effect.value >> (8U * i));
            }
        }
        return true;
    };
    for (unsigned stream = 0; stream < 4; ++stream) {
        const auto begin = begin_millennium_dos_secondary_special_stream(game, memory, sequence.game_segment, dialog, stream);
        if (!begin || !append(*begin)) { out.error = "MCGA dialog stream begin rejected"; return out; }
        const auto rendered = execute_millennium_dos_mcga_dialog_stream(game, bank, driver, memory, vga,
            sequence.generation, sequence.game_segment, bs, ds, dialog, stream);
        if (!rendered.accepted) { out.error = rendered.error; return out; }
        if (!append(rendered.effects)) { out.error = "MCGA dialog stream effects rejected"; return out; }
        out.glyphs_written += rendered.glyphs_written;
        out.terminator_offset = rendered.terminator_offset;
    }
    out.effects = {"millennium-mcga-dialog-" + std::to_string(sequence.generation)
        + "-" + std::to_string(initial.revision()), true, {}};
    for (const auto& [location, value] : writes)
        out.effects.effects.push_back({out.effects.effects.size() + 1U, location,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
