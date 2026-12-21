#pragma once
#include "engine/deuteros_amiga_automatic_research_shared_return_eon.hpp"
#include "engine/deuteros_amiga_callback_third_field_eon.hpp"

namespace eon {
namespace deuteros_automatic_research_pending_detail {
// Admit $22bb4 with a pending turn. The numeric branch reuses the bounded
// formatter services; the original callback selection is irrelevant here.
template <typename Caller>
[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance(
    const DeuterosAmigaAutomaticResearchReturnEon& returned, const Caller& caller,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaAutomaticResearchSharedReturnEon out;
    const auto generation = caller.generation;
    const auto* display = &graphics;
    if (!returned.accepted || returned.stop_before_address != 0x23e40 || !generation
        || generation != graphics.generation || !caller.pulse || !caller.caller_event
        || read(memory, 0x20291, 1) != 1 || !read(memory, 0x137f6, 1)
        || !matches(memory, 0x22bb4, 0x16, "ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9")
        || !matches(memory, 0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")) {
        out.error = "Pending automatic Research shared return lacks its owned service";
        return out;
    }
    auto next = memory;
    if (*read(next, 0x137f6, 1)) {
        const auto position = read(next, 0x22bae, 2), value = read(next, 0x1378e, 4);
        if (!display || display->generation != generation || !position || !value
            || read(next, 0x1f98e, 1) != 0 || read(next, 0x1f168, 4) != display->display_base
            || display->display_byte_count != 0x7d00
            || !matches(next, 0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")
            || !matches(next, 0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732")
            || !matches(next, 0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
            || !matches(next, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
            || !matches(next, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")) {
            out.error = "Automatic Research numeric path lacks its owned display or source";
            return out;
        }
        const auto offset = std::min(*position & 0xffU, 0x30U) * 0xa0U + (*position >> 8U);
        const auto cursor = (display->display_base & 0xffff0000U)
            | ((display->display_base + offset) & 0xffffU);
        if (offset >= 0x1f40U || cursor != display->display_base + offset
            || static_cast<std::uint64_t>(display->display_base) + 0x7d00U > 0x1000000U) {
            out.error = "Automatic Research numeric cursor exceeds the display";
            return out;
        }
        const auto scope = "-automatic-research-" + std::to_string(caller.pulse)
            + "-" + std::to_string(memory.revision());
        using Width = MemoryTransferElementWidth;
        const auto positioned = next.apply({"deuteros-automatic-research-position-" + scope, true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, *position},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
        if (!positioned.accepted) { out.error = positioned.error; return out; }
        DeuterosAmigaCallbackCursorEonCheckpoint start;
        start.generation = generation;
        start.position_word = static_cast<std::uint16_t>(*position);
        start.display_offset = offset;
        start.cursor = cursor;
        start.eon_positioned = true;
        const auto numeric = advance_deuteros_amiga_callback_numeric(start, next, scope);
        if (!numeric.accepted) { out.error = numeric.error; return out; }
        const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, *display, next, scope);
        if (!first.accepted) { out.error = first.error; return out; }
        const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, *display, next, scope);
        if (!separator.accepted) { out.error = separator.error; return out; }
        const auto second = advance_deuteros_amiga_callback_second_field(
            separator.checkpoint, numeric.checkpoint, *display, next, scope);
        if (!second.accepted) { out.error = second.error; return out; }
        const auto second_render = advance_deuteros_amiga_callback_second_render(second.checkpoint, *display, next, scope);
        if (!second_render.accepted) { out.error = second_render.error; return out; }
        const auto third = advance_deuteros_amiga_callback_third_field(
            second_render.checkpoint, numeric.checkpoint, *display, next, scope);
        if (!third.accepted) { out.error = third.error; return out; }
    }

    const auto applied = next.apply({"automatic-research-pending-clear-" + std::to_string(generation)
        + "-" + std::to_string(caller.pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    const auto shared = advance_deuteros_amiga_automatic_research_shared_return(returned, caller, graphics, next);
    if (!shared.accepted) return shared;
    memory = std::move(next);
    return shared;
}
} // namespace deuteros_automatic_research_pending_detail

// The two receipts retain their distinct call sites and are checked by the
// shared-return adapters before the candidate memory is committed.
[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance_deuteros_amiga_automatic_research_pending_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    const DeuterosAmigaResearchTurnDeliveryEon& delivery,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!delivery.accepted || delivery.original_execution_observed || delivery.stop_before_address != 0x23cda) {
        DeuterosAmigaAutomaticResearchSharedReturnEon out;
        out.error = "Pending automatic Research shared return lacks its owned non-expiring delivery";
        return out;
    }
    return deuteros_automatic_research_pending_detail::advance(returned, delivery, graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance_deuteros_amiga_automatic_research_pending_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    const DeuterosTurnExpiryDrawEon& draw,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!draw.accepted || !draw.eon_copied || draw.original_execution_observed
        || draw.stop_before_address != 0x23cd6 || draw.copied_bytes != 192) {
        DeuterosAmigaAutomaticResearchSharedReturnEon out;
        out.error = "Pending automatic Research shared return lacks its owned expiry draw";
        return out;
    }
    return deuteros_automatic_research_pending_detail::advance(returned, draw, graphics, memory);
}
} // namespace eon
