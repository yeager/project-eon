#pragma once
#include "engine/deuteros_amiga_research_turn_status_bar_glyph_eon.hpp"

namespace eon {
// Resume $25178 after the rendered marker. The saved row coordinates
// advance once per pair of bars, and DBRA limits the scan to 16 bars.
[[nodiscard]] inline DeuterosResearchTurnStatusRedrawEon resume_deuteros_research_turn_status_redraw(
    const DeuterosResearchTurnStatusBarGlyphEon& glyph, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory, std::uint64_t execution_id = 0) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnStatusRedrawEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!glyph.accepted || glyph.original_execution_observed || glyph.bar >= 16
        || glyph.stop_before_address != (glyph.bar % 2U ? 0x25222U : 0x251deU)
        || !graphics.generation || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f974, 4) != glyph.cursor_after || glyph.cursor_after != glyph.cursor + 1U
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f96c, 4) != glyph.foreground
        || !matches(memory, 0x25178, 0xc8, "1a63c8167da3dd2af228bb3ed6b3e8f0ba5a43806d16282577038ec65d1b300c"))
        return reject("Research redraw resume lacks owned glyph or source");
    const auto selection = read(memory, 0x19dff, 1);
    if (!selection) return reject("Research redraw resume selection is unowned");
    for (std::uint32_t bar = glyph.bar + 1U; bar < 16; ++bar) {
        const auto address = 0x19e54U + (bar / 2U) * 0x28U + (bar % 2U) * 0x280U;
        const auto identity = read(memory, address, 1), progress = read(memory, address + 2U, 1);
        if (!identity || !progress) return reject("Research redraw resumed bar is unowned");
        if (!*progress) continue;
        const bool selected = *identity == (*selection ? *selection : 0xffU);
        const auto color = deuteros_amiga_research_status_color_eon(static_cast<std::uint8_t>(*progress), bar % 2U != 0, selected);
        if (selected) {
            const auto applied = memory.apply({"research-redraw-resume-color-" + std::to_string(memory.revision())
                + (execution_id ? "-execution-" + std::to_string(execution_id) : ""),
                true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, color.selected_color}}});
            if (!applied.accepted) return reject(applied.error);
        }
        out.bar = bar; out.selected = selected; out.color_command = color.command; out.selected_color = color.selected_color;
        out.saved_d0 = 0x2307U + (bar / 2U) * 2U; out.saved_d1 = 0x2507U + (bar / 2U) * 2U;
        out.saved_d3 = *selection ? *selection : 0xffffU;
        out.stop_before_address = bar % 2U ? 0x25214U : 0x251d0U; out.accepted = true;
        return out;
    }
    const auto applied = memory.apply({"research-redraw-resume-empty-" + std::to_string(memory.revision())
        + (execution_id ? "-execution-" + std::to_string(execution_id) : ""),
        true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    out.stop_before_address = 0x2529c; out.accepted = true;
    return out;
}
} // namespace eon
