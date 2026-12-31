#pragma once

#include "engine/millennium_dos_research_panel.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_secondary_assignment_return.hpp"

namespace eon {

struct MillenniumDosResearchPanelCursorReturn {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

[[nodiscard]] inline MillenniumDosResearchPanelCursorReturn show_millennium_dos_research_panel_cursor(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosResearchPanelCursorReturn out;
    out.error = "Research cursor show lacks owned caller";
    if (!prior.map_research_panel || !prior.map_navigation || prior.next_instruction != 0x8142
        || prior.next_target != 0x0b76 || prior.ax != 3) return out;
    const auto byte = [&](std::uint16_t at) { return initial.read_dos_owned_byte(prior.game_segment, at); };
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return out;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held = mouse->buttons != 0;
    }
    if (held) {
        out.checkpoint = prior; out.memory = initial; out.vga = initial_vga;
        out.accepted = true; out.error.clear(); return out;
    }
    // $8142 executes after $0b76 returns, before the $0bdf tail jump.
    // The map action byte must be cleared before the cursor is shown.
    for (unsigned i = 0; i < 8; ++i)
        if (byte(static_cast<std::uint16_t>(0x8142 + i)) != game[0x8042 + i]) return out;
    auto cursor = prior;
    cursor.next_instruction = 0x76ec; cursor.next_target = 0x0bdf;
    auto memory = initial;
    auto vga = initial_vga;
    NativeRuntimeEffectBatch returned{"research-cursor-return-" + std::to_string(initial.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9},
          MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    const auto cleared = memory.apply(returned);
    if (!cleared.accepted) { out.error = cleared.error; return out; }
    const auto shown = draw_millennium_dos_status_cursor(game, cursor, memory, vga.checkpoint(), mouse);
    if (!shown.accepted) { out.error = shown.error; return out; }
    if (!shown.effects.effects.empty()) {
        if (vga.checkpoint().current_mode == 0x0e) {
            const auto ports = vga.execute_ega_status_cursor_ports(game, prior.generation);
            if (!ports.accepted) { out.error = ports.error; return out; }
        } else if (vga.checkpoint().current_mode != 0x13) return out;
        const auto applied = memory.apply(shown.effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76;
    out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear(); return out;
}

// $7fd0 calls cursor hide. Retain the panel caller while using the shared
// cursor ABI for its actual aperture writes, then evaluate the $7fd0 return.
[[nodiscard]] inline MillenniumDosResearchPanelCursorReturn finish_millennium_dos_research_panel_cursor_hide(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosResearchPanelCursorReturn out;
    out.error = "Research panel cursor hide requires its owned $7fd0 caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_research_panel || prior.next_instruction != 0x7fd0
        || prior.next_target != 0xbd7 || (prior.status_video_segment && prior.status_video_segment != 0xa000)) return out;
    const auto keyboard = initial.read_dos_owned_byte(prior.game_segment, 0x07f9);
    if (!keyboard || *keyboard > 1 || (!*keyboard && (!mouse || mouse->buttons > 3))) {
        out.error = "Research panel cursor hide lacks owned input state"; return out;
    }
    if (initial.read_dos_owned_byte(prior.game_segment, 0x0107) != 0
        || initial.read_dos_owned_byte(prior.game_segment, 0x0108) != 0xa0) {
        out.error = "Research panel cursor hide lacks owned A000 aperture"; return out;
    }
    auto memory = initial;
    auto vga = initial_vga;
    auto cursor = prior;
    cursor.next_instruction = 0x76dc;
    cursor.cx = 0x7fb0;
    cursor.status_video_segment = 0xa000;
    const auto hidden = draw_millennium_dos_status_cursor(game, cursor, memory, vga.checkpoint(), mouse);
    if (!hidden.accepted) { out.error = hidden.error; return out; }
    if (!hidden.effects.effects.empty()) {
        if (vga.checkpoint().current_mode == 0x0e) {
            const auto ports = vga.execute_ega_status_cursor_ports(game, prior.generation);
            if (!ports.accepted) { out.error = ports.error; return out; }
        } else if (vga.checkpoint().current_mode != 0x13) return out;
        const auto applied = memory.apply(hidden.effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
    }
    if (prior.secondary_assignment_return_active) {
        const auto status = advance_millennium_dos_secondary_assignment_status(game, prior, memory, 0xbd7);
        if (!status.accepted) { out.error = status.error; return out; }
        const auto applied = memory.apply(status.effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
        out.checkpoint = status.checkpoint;
        out.checkpoint.status_video_segment = 0xa000;
        out.memory = std::move(memory); out.vga = std::move(vga);
        out.accepted = true; out.error.clear(); return out;
    }
    MillenniumDosResearchPanelCall previous;
    previous.accepted = true; previous.target = 0xbd7; previous.return_instruction = 0x7fd0;
    const auto next = advance_millennium_dos_research_panel(game, memory, prior.game_segment, previous, 0xbd7, 0x7fd0);
    if (!next.accepted) { out.error = "Research panel drawing after cursor hide is detached"; return out; }
    if (!next.effects.effects.empty()) {
        const auto applied = memory.apply(next.effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
    }
    out.checkpoint = prior;
    out.checkpoint.status_video_segment = 0xa000;
    out.checkpoint.next_instruction = next.return_instruction;
    out.checkpoint.next_target = next.target;
    out.checkpoint.ax = next.argument;
    out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear();
    return out;
}

} // namespace eon
