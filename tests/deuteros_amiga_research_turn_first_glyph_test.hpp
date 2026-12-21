#pragma once

#include "engine/deuteros_amiga_research_turn_first_glyph_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_first_glyph(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"research-turn-glyph-fixture", true, {}};
    const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x22d34, Width::word, 5); put(0x19d24, Width::longword, 0x19dfc); put(0x19dfc, Width::word, 0);
    put(0x1f98e, Width::byte, 0); put(0x1f168, Width::longword, 0x50000);
    put(0x1f97c, Width::longword, 0x1c482); put(0x1f99c, Width::longword, 0x1f46e);
    put(0x1f9a0, Width::longword, 1); put(0x1c5da, Width::word, 0x0c33);
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned plane = 0; plane < 4; ++plane)
            put(0x5186d + row * 0x28U + plane * 0x1f40U, Width::byte, 0xff);
    assert(memory.apply(setup).accepted);
    DeuterosTurnPostQueueFlagsEon flags;
    flags.accepted = true; flags.stop_before_address = 0x23e28;
    const auto dispatch = advance_deuteros_turn_mode_dispatch(flags, memory);
    const auto entry = advance_deuteros_research_turn_mode_entry(dispatch, memory);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    const auto position = advance_deuteros_research_turn_text_position(entry, display, memory);
    const auto color = advance_deuteros_research_turn_color(position, memory);
    assert(color.accepted);
    auto broken = memory;
    assert(broken.apply({"glyph-damaged", true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1fc22},
        Width::byte, NativeRuntimeByteOrder::big_endian, *read(broken, 0x1fc22, 1) ^ 1U}}}).accepted);
    const auto revision = broken.revision();
    assert(!advance_deuteros_research_turn_first_glyph(entry, position, color, display, broken).accepted
        && broken.revision() == revision);
    const auto glyph = advance_deuteros_research_turn_first_glyph(entry, position, color, display, memory);
    assert(glyph.accepted && glyph.glyph == 0x4e && glyph.stream == 0x1cab0
        && glyph.next_stream == 0x1cab1 && glyph.cursor_after == 0x5186e
        && glyph.stop_before_address == 0x1fac6 && read(memory, 0x1f974, 4) == glyph.cursor_after);
    const auto font = memory.read_linear_range(0x1f46e + (0x4e - 0x20) * 8, 8);
    const auto bg = memory.read_linear_range(color.background, 8);
    const auto fg = memory.read_linear_range(color.foreground, 8);
    assert(font && bg && fg);
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto bits = (*font)[row];
            const auto expected = (static_cast<std::uint8_t>(~bits) & (*bg)[plane * 2U + 1U])
                | (bits & (*fg)[plane * 2U + 1U]);
            assert(read(memory, 0x5186dU + row * 0x28U + plane * 0x1f40U, 1) == static_cast<unsigned>(expected));
        }
}
} // namespace eon::test
