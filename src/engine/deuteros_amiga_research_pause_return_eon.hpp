#pragma once

#include "engine/deuteros_amiga_research_hover_loop_eon.hpp"
#include "engine/deuteros_amiga_callback_third_field_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchPauseReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// $40574 calls $222c0, which can return into $4057a after the
// $22bb4 pause service. Admit only the immediate $22bca RTS branch.
[[nodiscard]] inline DeuterosAmigaResearchPauseReturnEon
advance_deuteros_amiga_research_pause_return(
    const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaCallbackSelectorReturnEonCheckpoint& returned,
    NativeRuntimeMemory& memory, const DeuterosAmigaGraphicsEonCheckpoint* graphics = nullptr) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchPauseReturnEon result;
    if (!selected.accepted || !selected.generation || !selected.host_event_count
        || !selected.selection.sequence || selected.selection.selector_changed
        || !returned.eon_applied || returned.original_execution_observed
        || returned.generation != selected.generation || returned.stop_before_address != 0x22bbc
        || read(memory, 0x22292, 4) != selected.selection.selector_identity
        || read(memory, 0x2229e, 2) != selected.selection.selector_index
        || !read(memory, 0x137f6, 1) || !read(memory, 0x20291, 1)
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory, 0x22bb4, 0x22, "dd7120183da82bc5d4bf32f45f09b7adf948c8dfa521f7ed83c3066ea893a07f")) {
        result.error = "Deuteros Research pause return lacks its owned immediate branch";
        return result;
    }
    auto next = memory;
    if (*read(next, 0x137f6, 1)) {
        const auto position = read(next, 0x22bae, 2), value = read(next, 0x1378e, 4);
        if (!graphics || graphics->generation != selected.generation || !position || !value
            || read(next, 0x1f98e, 1) != 0 || read(next, 0x1f168, 4) != graphics->display_base
            || graphics->display_byte_count != 0x7d00
            || !matches(next, 0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")
            || !matches(next, 0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732")
            || !matches(next, 0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
            || !matches(next, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
            || !matches(next, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")) {
            result.error = "Deuteros Research pause numeric path lacks its owned display or source";
            return result;
        }
        const auto offset = std::min(*position & 0xffU, 0x30U) * 0xa0U + (*position >> 8U);
        const auto cursor = (graphics->display_base & 0xffff0000U)
            | ((graphics->display_base + offset) & 0xffffU);
        if (offset >= 0x1f40U || cursor != graphics->display_base + offset
            || static_cast<std::uint64_t>(graphics->display_base) + 0x7d00U > 0x1000000U) {
            result.error = "Deuteros Research pause numeric cursor exceeds the display";
            return result;
        }
        const auto scope = "-research-pause-" + std::to_string(selected.selection.sequence)
            + "-" + std::to_string(memory.revision());
        using Width = MemoryTransferElementWidth;
        const auto positioned = next.apply({"deuteros-research-pause-position-" + scope, true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, *position},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
        if (!positioned.accepted) { result.error = positioned.error; return result; }
        DeuterosAmigaCallbackCursorEonCheckpoint start;
        start.generation = selected.generation;
        start.position_word = static_cast<std::uint16_t>(*position);
        start.display_offset = offset;
        start.cursor = cursor;
        start.eon_positioned = true;
        const auto numeric = advance_deuteros_amiga_callback_numeric(start, next, scope);
        if (!numeric.accepted) { result.error = numeric.error; return result; }
        const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, *graphics, next, scope);
        if (!first.accepted) { result.error = first.error; return result; }
        const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, *graphics, next, scope);
        if (!separator.accepted) { result.error = separator.error; return result; }
        const auto second = advance_deuteros_amiga_callback_second_field(
            separator.checkpoint, numeric.checkpoint, *graphics, next, scope);
        if (!second.accepted) { result.error = second.error; return result; }
        const auto second_render = advance_deuteros_amiga_callback_second_render(second.checkpoint, *graphics, next, scope);
        if (!second_render.accepted) { result.error = second_render.error; return result; }
        const auto third = advance_deuteros_amiga_callback_third_field(
            second_render.checkpoint, numeric.checkpoint, *graphics, next, scope);
        if (!third.accepted) { result.error = third.error; return result; }
    }
    const auto applied = next.apply({"deuteros-research-pause-return-" + std::to_string(selected.generation)
        + "-" + std::to_string(selected.selection.sequence), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    memory = std::move(next);
    result.generation = selected.generation;
    result.selection_sequence = selected.selection.sequence;
    result.host_event_count = selected.host_event_count;
    result.stop_before_address = 0x4057a;
    result.accepted = true;
    return result;
}

} // namespace eon
