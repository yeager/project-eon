#pragma once

#include "engine/deuteros_amiga_research_turn_status_redraw_complete_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_status_redraw(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"research-redraw-fixture", true, {}};
    const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x22d34, Width::word, 5); put(0x19d24, Width::longword, 0x19dfc); put(0x19dfc, Width::word, 0);
    put(0x1f98e, Width::byte, 0); put(0x1f168, Width::longword, 0x50000);
    put(0x1f97c, Width::longword, 0x1c482); put(0x1f99c, Width::longword, 0x1f46e);
    put(0x1f9a0, Width::longword, 1); put(0x1c5da, Width::word, 0x0c33);
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned plane = 0; plane < 4; ++plane)
                put(0x5186dU + x + row * 0x28U + plane * 0x1f40U, Width::byte, 0xff);
    assert(memory.apply(setup).accepted);
    DeuterosTurnPostQueueFlagsEon flags;
    flags.accepted = true; flags.stop_before_address = 0x23e28;
    const auto dispatch = advance_deuteros_turn_mode_dispatch(flags, memory);
    const auto entry = advance_deuteros_research_turn_mode_entry(dispatch, memory);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    const auto position = advance_deuteros_research_turn_text_position(entry, display, memory);
    const auto color = advance_deuteros_research_turn_color(position, memory);
    const auto first = advance_deuteros_research_turn_first_glyph(entry, position, color, display, memory);
    assert(first.accepted);
    auto label = advance_deuteros_research_turn_glyph_continue(first, display, memory);
    for (unsigned i = 0; label.accepted && !label.terminated && i < 8; ++i)
        label = advance_deuteros_research_turn_glyph_continue(label, display, memory);
    assert(label.accepted && label.terminated);
    assert(memory.apply({"research-redraw-status", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto changed = advance_deuteros_research_turn_status_after_label(label, display, memory);
    assert(changed.accepted && changed.stop_before_address == 0x25298);
    NativeRuntimeEffectBatch bars{"research-redraw-bars", true, {}};
    const auto put_bar = [&bars](std::uint32_t at, std::uint32_t value) {
        bars.effects.push_back({bars.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, Width::byte,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned i = 0; i < 16; ++i) {
        const auto at = 0x19e54U + (i / 2U) * 0x28U + (i % 2U) * 0x280U;
        put_bar(at, i + 1U); put_bar(at + 2U, 0);
    }
    assert(memory.apply(bars).accepted);
    auto empty = memory;
    const auto none = advance_deuteros_research_turn_status_redraw(changed, empty);
    assert(none.accepted && none.bar == 16 && none.stop_before_address == 0x2529c);
    assert(memory.apply({"research-redraw-selected", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dff}, Width::byte, NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1a0d6}, Width::byte, NativeRuntimeByteOrder::big_endian, 20}
    }}).accepted);
    const auto selected = advance_deuteros_research_turn_status_redraw(changed, memory);
    assert(selected.accepted && selected.bar == 1 && selected.selected && selected.color_command == 14
        && selected.stop_before_address == 0x25214 && read(memory, 0x202b8, 1) == 3);
    auto invalid = selected; invalid.bar = 16;
    const auto revision = memory.revision();
    assert(!advance_deuteros_research_turn_status_bar_glyph(invalid, display, memory).accepted
        && memory.revision() == revision);
    NativeRuntimeEffectBatch pixels{"research-redraw-pixels", true, {}};
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned plane = 0; plane < 4; ++plane)
            pixels.effects.push_back({pixels.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x50485U + row * 0x28U + plane * 0x1f40U},
                Width::byte, NativeRuntimeByteOrder::big_endian, 0xa5});
    assert(memory.apply(pixels).accepted);
    auto repeated = memory;
    const auto invalid_execution = repeated.revision();
    assert(!complete_deuteros_research_turn_status_redraw(selected, display, repeated, 0).accepted
        && repeated.revision() == invalid_execution);
    const auto completed = complete_deuteros_research_turn_status_redraw(selected, display, repeated, 1);
    assert(completed.accepted && completed.rendered_bars == 1 && completed.execution_id == 1
        && completed.dispatch.selected == 2 && completed.dispatch.record == 0x19e7c
        && completed.dispatch.stop_before_address == 0x252b8);
    assert(repeated.apply({"research-second-turn", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dff}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto second_status = advance_deuteros_research_turn_status_after_label(label, display, repeated);
    assert(second_status.accepted && second_status.stop_before_address == 0x25298);
    const auto second_scan = advance_deuteros_research_turn_status_redraw(second_status, repeated);
    const auto second = complete_deuteros_research_turn_status_redraw(second_scan, display, repeated, 2);
    assert(second.accepted && second.execution_id == 2 && second.dispatch.selected == 0
        && second.dispatch.stop_before_address == 0x252c6);
    const auto glyph = advance_deuteros_research_turn_status_bar_glyph(selected, display, memory);
    assert(glyph.accepted && glyph.cursor == 0x50485 && glyph.cursor_after == 0x50486
        && glyph.stop_before_address == 0x25222 && glyph.foreground == 0x1f95c);
    const auto font = memory.read_linear_range(0x1f646, 8), masks = memory.read_linear_range(glyph.foreground, 8);
    assert(font && masks);
    assert(deuteros_research_turn_status_bar_glyph_projection(display, memory) == glyph.cursor);
    auto damaged_glyph = memory;
    std::uint32_t row = 0;
    while (row < 8 && !(*font)[row]) ++row;
    assert(row < 8);
    const auto bit = static_cast<std::uint32_t>((*font)[row]) & (0U - static_cast<std::uint32_t>((*font)[row]));
    const auto at = glyph.cursor + row * 0x28U;
    const auto pixel = read(damaged_glyph, at, 1);
    assert(pixel && damaged_glyph.apply({"research-redraw-damaged-glyph", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, at}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *pixel ^ bit}}}).accepted);
    assert(!deuteros_research_turn_status_bar_glyph_projection(display, damaged_glyph));
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto expected = (0xa5U & static_cast<std::uint8_t>(~(*font)[row]))
                | ((*masks)[plane * 2U + 1U] & (*font)[row]);
            assert(read(memory, 0x50485U + row * 0x28U + plane * 0x1f40U, 1) == expected);
        }
    auto damaged = empty;
    const auto opcode = read(damaged, 0x25178, 1);
    assert(opcode && damaged.apply({"research-redraw-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x25178}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *opcode ^ 1U}}}).accepted);
    const auto damaged_revision = damaged.revision();
    assert(!advance_deuteros_research_turn_status_redraw(changed, damaged).accepted
        && damaged.revision() == damaged_revision);
}
} // namespace eon::test
