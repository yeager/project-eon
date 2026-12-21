#pragma once

#include "engine/deuteros_amiga_automatic_research_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_automatic_research_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"automatic-research-fixture", true, {}};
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
    assert(memory.apply({"automatic-research-status", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto changed = advance_deuteros_research_turn_status_after_label(label, display, memory);
    assert(changed.accepted && changed.stop_before_address == 0x25298);
    NativeRuntimeEffectBatch bars{"automatic-research-bars", true, {}};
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
    assert(empty.apply({"automatic-research-zero-selection", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dff}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto completed = complete_deuteros_research_turn_status_redraw(none, display, empty, 1);
    assert(completed.accepted && completed.dispatch.stop_before_address == 0x252c6);
    auto marker = empty;
    assert(marker.apply({"automatic-research-marker-status", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte, NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte, NativeRuntimeByteOrder::big_endian, 2}
    }}).accepted);
    const auto returned = advance_deuteros_amiga_automatic_research_zero_return(completed, display, empty);
    assert(returned.accepted && returned.stop_before_address == 0x23e40 && read(empty, 0x1f98c, 1) == 0);
    const auto pending = advance_deuteros_amiga_automatic_research_zero_return(completed, display, marker);
    assert(pending.accepted && pending.stop_before_address == 0x25374);
    auto invalid = completed; invalid.execution_id = 0;
    const auto revision = empty.revision();
    assert(!advance_deuteros_amiga_automatic_research_zero_return(invalid, display, empty).accepted
        && empty.revision() == revision);
}
} // namespace eon::test
