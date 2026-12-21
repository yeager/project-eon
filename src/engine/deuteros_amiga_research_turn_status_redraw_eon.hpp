#pragma once
#include "engine/deuteros_amiga_research_turn_status_after_label_eon.hpp"
#include "engine/deuteros_amiga_research_status_prefix_eon.hpp"

namespace eon {
struct DeuterosResearchTurnStatusRedrawEon {
    bool accepted = false, original_execution_observed = false, selected = false;
    std::uint32_t bar = 16, saved_d0 = 0, saved_d1 = 0, saved_d3 = 0;
    std::uint32_t color_command = 0, selected_color = 0, stop_before_address = 0;
    std::string error;
};

// $25298 calls $25178 before checking the descriptor. Scan its two
// interleaved rows, stopping before the first separate color service.
[[nodiscard]] inline DeuterosResearchTurnStatusRedrawEon advance_deuteros_research_turn_status_redraw(
    const DeuterosResearchTurnStatusAfterLabelEon& status, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnStatusRedrawEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!status.accepted || status.original_execution_observed || status.stop_before_address != 0x25298
        || status.status == status.previous || read(memory, 0x19dfe, 1) != status.status
        || read(memory, 0x19e01, 1) != status.status || read(memory, 0x19d24, 4) != 0x19dfc
        || !matches(memory, 0x25298, 0x2e, "6e9c3c5355a58cac8d54251bfaef6f7f32013004aac6f301bfb90529aed352bf")
        || !matches(memory, 0x25178, 0xc8, "1a63c8167da3dd2af228bb3ed6b3e8f0ba5a43806d16282577038ec65d1b300c"))
        return reject("Research redraw lacks owned status or source");
    const auto selected = read(memory, 0x19dff, 1);
    if (!selected) return reject("Research redraw selection is unowned");
    const auto selected_byte = *selected ? *selected : 0xffU;
    for (std::uint32_t bar = 0; bar < 16; ++bar) {
        const auto address = 0x19e54U + (bar / 2U) * 0x28U + (bar % 2U) * 0x280U;
        const auto identity = read(memory, address, 1), progress = read(memory, address + 2U, 1);
        if (!identity || !progress) return reject("Research redraw bar is unowned");
        if (!*progress) continue;
        const bool match = *identity == selected_byte;
        const auto color = deuteros_amiga_research_status_color_eon(static_cast<std::uint8_t>(*progress), bar % 2U != 0, match);
        if (match) {
            const auto applied = memory.apply({"research-redraw-color-" + std::to_string(memory.revision()), true, {{
                1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, color.selected_color}}});
            if (!applied.accepted) return reject(applied.error);
        }
        out.bar = bar; out.selected = match; out.color_command = color.command; out.selected_color = color.selected_color;
        out.saved_d0 = 0x2307U + (bar / 2U) * 2U; out.saved_d1 = 0x2507U + (bar / 2U) * 2U;
        out.saved_d3 = *selected ? *selected : 0xffffU;
        out.stop_before_address = bar % 2U ? 0x25214U : 0x251d0U;
        out.accepted = true;
        return out;
    }
    const auto applied = memory.apply({"research-redraw-empty-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    out.stop_before_address = 0x2529c; out.accepted = true;
    return out;
}
} // namespace eon
