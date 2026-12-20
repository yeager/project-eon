#pragma once

#include "engine/deuteros_amiga_research_status_render_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchStatusReturnEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t rendered_bars = 0, selected_record = 0, stop_before_address = 0;
    bool eon_resolved = false, original_execution_observed = false;
};

// Resume the remaining $25178 status bars after the first glyph and follow
// $2529c's selected-record branch. Stop before the stack push / external
// rectangle call; no clock, input, or unowned status values are synthesized.
[[nodiscard]] inline DeuterosAmigaResearchStatusReturnEon
advance_deuteros_amiga_research_status_return_eon(
    const DeuterosAmigaResearchStatusPrefixEon& prefix,
    const DeuterosAmigaResearchStatusRenderEon& rendered,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!prefix.accepted || !prefix.eon_resolved || prefix.original_execution_observed
        || !rendered.accepted || !rendered.eon_rendered || rendered.original_execution_observed
        || !prefix.generation || prefix.generation != graphics.generation
        || rendered.generation != prefix.generation || !prefix.selection_sequence
        || rendered.selection_sequence != prefix.selection_sequence || prefix.status_pointer != 0x19dfc
        || (prefix.stop_before_address != 0x251d0 && prefix.stop_before_address != 0x25214)
        || rendered.stop_before_address != (prefix.stop_before_address == 0x251d0 ? 0x251deU : 0x25222U)
        || prefix.saved_d0 < 0x2307 || prefix.saved_d0 > 0x2315
        || ((prefix.saved_d0 - 0x2307U) % 2U) != 0
        || prefix.saved_d1 != prefix.saved_d0 + 0x200U
        || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x1f974, 4) != rendered.cursor_after
        || read(memory, 0x1f96c, 4) != rendered.foreground
        || read(memory, 0x1f98c, 1) != 1
        || !matches(memory, 0x25178, 0xc8, "1a63c8167da3dd2af228bb3ed6b3e8f0ba5a43806d16282577038ec65d1b300c")
        || !matches(memory, 0x25298, 0x2e, "6e9c3c5355a58cac8d54251bfaef6f7f32013004aac6f301bfb90529aed352bf"))
        return reject("Deuteros Research status return lacks its owned prefix or code");
    const auto selected = read(memory, 0x19dff, 1);
    if (!selected || *selected > 16U || prefix.saved_d3 != (*selected ? *selected : 0xffffU)
        || prefix.first_value != (*selected ? *selected : 0xffU))
        return reject("Deuteros Research status selection changed or is unsupported");
    const auto first_bar = static_cast<std::uint32_t>((prefix.saved_d0 - 0x2307U) / 2U) * 2U
        + (prefix.stop_before_address == 0x25214 ? 1U : 0U);
    const auto selected_byte = *selected ? *selected : 0xffU;
    const auto first_address = 0x19e54U + (first_bar / 2U) * 0x28U + (first_bar % 2U) * 0x280U;
    const auto first_identity = read(memory, first_address, 1);
    const auto first_progress = read(memory, first_address + 2U, 1);
    if (!first_identity || !first_progress || !*first_progress)
        return reject("Deuteros Research first status bar is unowned or changed");
    const auto first_color = deuteros_amiga_research_status_color_eon(
        static_cast<std::uint8_t>(*first_progress), (first_bar % 2U) != 0, *first_identity == selected_byte);
    if (prefix.color_command != first_color.command
        || rendered.foreground != 0x1f8ecU + static_cast<std::uint32_t>(first_color.command) * 8U)
        return reject("Deuteros Research first status color changed");
    auto next = memory;
    std::uint32_t count = 1;
    const auto scope = std::string("-continuation-") + std::to_string(prefix.selection_sequence);
    for (std::uint32_t bar = first_bar + 1U; bar < 16U; ++bar) {
        const auto address = 0x19e54U + (bar / 2U) * 0x28U + (bar % 2U) * 0x280U;
        const auto identity = read(next, address, 1);
        const auto progress = read(next, address + 2U, 1);
        if (!identity || !progress) return reject("Deuteros Research remaining status is unowned");
        if (!*progress) continue;
        const auto color = deuteros_amiga_research_status_color_eon(
            static_cast<std::uint8_t>(*progress), (bar % 2U) != 0, *identity == selected_byte);
        const auto bar_scope = scope + "-" + std::to_string(bar);
        if (*identity == selected_byte) {
            const auto write = next.apply({"deuteros-research-status-color-" + std::to_string(prefix.generation)
                + bar_scope, true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, color.selected_color}}});
            if (!write.accepted) return reject(write.error);
        }
        DeuterosAmigaResearchStatusPrefixEon current = prefix;
        current.saved_d0 = static_cast<std::uint16_t>(0x2307U + (bar / 2U) * 2U);
        current.saved_d1 = static_cast<std::uint16_t>(0x2507U + (bar / 2U) * 2U);
        current.color_command = color.command;
        current.stop_before_address = (bar % 2U) ? 0x25214U : 0x251d0U;
        const auto draw = advance_deuteros_amiga_research_status_render_eon(current, graphics, next, bar_scope);
        if (!draw.accepted) return reject(draw.error);
        ++count;
    }
    const auto clear = next.apply({"deuteros-research-status-return-" + std::to_string(prefix.generation)
        + scope, true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!clear.accepted) return reject(clear.error);
    result.generation = prefix.generation;
    result.selection_sequence = prefix.selection_sequence;
    result.rendered_bars = count;
    result.selected_record = *selected ? 0x19e54U + (*selected - 1U) * 0x28U : 0;
    // At $252b8 A1 holds the record, before it is pushed. A zero selection
    // branches directly to $252c6.
    result.stop_before_address = *selected ? 0x252b8U : 0x252c6U;
    result.eon_resolved = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
