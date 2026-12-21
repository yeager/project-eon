#pragma once
#include "engine/deuteros_amiga_released_training_call_eon.hpp"
#include "engine/deuteros_amiga_callback_third_field_eon.hpp"
namespace eon {
[[nodiscard]] inline bool advance_deuteros_amiga_released_mode_zero_pause(
    const DeuterosAmigaReleasedTrainingCallEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto* display = &graphics;
    if (!deuteros_released_training_call_valid(call) || call.generation != graphics.generation
        || read(memory, 0x38cba, 1) != 0 || read(memory, 0x1c396, 1) != 0
        || !read(memory, 0x20291, 1) || !read(memory, 0x137f6, 1)
        || !matches(memory, 0x22bb4, 0x16, "ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9")
        || !matches(memory, 0x23e40, 0xe, "55cdc20ed2cb246c5d0e2779187c4beaa3f59e0eeb71165182b29c489495c88b")
        || !matches(memory, 0x23fa0, 0x10, "8ab48bec94779d20eba2a86615b1b025c6741b735fe379bbae0fa511a7cca88d")) return false;
    auto next = memory;
    if (*read(next, 0x20291, 1)) {
        if (*read(next, 0x137f6, 1)) {
        const auto position = read(next, 0x22bae, 2), value = read(next, 0x1378e, 4);
        if (!display || display->generation != call.generation || !position || !value
            || read(next, 0x1f98e, 1) != 0 || read(next, 0x1f168, 4) != display->display_base
            || display->display_byte_count != 0x7d00
            || !matches(next, 0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")
            || !matches(next, 0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732")
            || !matches(next, 0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
            || !matches(next, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
            || !matches(next, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")) {
            return false;
        }
        const auto offset = std::min(*position & 0xffU, 0x30U) * 0xa0U + (*position >> 8U);
        const auto cursor = (display->display_base & 0xffff0000U)
            | ((display->display_base + offset) & 0xffffU);
        if (offset >= 0x1f40U || cursor != display->display_base + offset
            || static_cast<std::uint64_t>(display->display_base) + 0x7d00U > 0x1000000U) {
            return false;
        }
        const auto scope = "-research-pause-" + std::to_string(call.host_event_count)
            + "-" + std::to_string(memory.revision());
        using Width = MemoryTransferElementWidth;
        const auto positioned = next.apply({"deuteros-research-pause-position-" + scope, true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, *position},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
        if (!positioned.accepted) { return false; }
        DeuterosAmigaCallbackCursorEonCheckpoint start;
        start.generation = call.generation;
        start.position_word = static_cast<std::uint16_t>(*position);
        start.display_offset = offset;
        start.cursor = cursor;
        start.eon_positioned = true;
        const auto numeric = advance_deuteros_amiga_callback_numeric(start, next, scope);
        if (!numeric.accepted) { return false; }
        const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, *display, next, scope);
        if (!first.accepted) { return false; }
        const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, *display, next, scope);
        if (!separator.accepted) { return false; }
        const auto second = advance_deuteros_amiga_callback_second_field(
            separator.checkpoint, numeric.checkpoint, *display, next, scope);
        if (!second.accepted) { return false; }
        const auto second_render = advance_deuteros_amiga_callback_second_render(second.checkpoint, *display, next, scope);
        if (!second_render.accepted) { return false; }
        const auto third = advance_deuteros_amiga_callback_third_field(
            second_render.checkpoint, numeric.checkpoint, *display, next, scope);
        if (!third.accepted) { return false; }
    }
    }
    using W = MemoryTransferElementWidth;
    const auto applied = next.apply({"deuteros-released-mode-zero-return-" + std::to_string(call.generation)
        + "-" + std::to_string(call.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, W::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc}, W::word, NativeRuntimeByteOrder::big_endian, 1}}});
    if (!applied.accepted) return false;
    memory = std::move(next);
    return true;
}
} // namespace eon
