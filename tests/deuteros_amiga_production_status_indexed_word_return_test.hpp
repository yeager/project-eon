#pragma once

#include "engine/deuteros_amiga_production_status_indexed_word_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_production_status_indexed_word_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"indexed-word-fixture", true, {}};
    const auto add = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x19d1e, Width::longword, 0x19dc6); add(0x19dc6, Width::word, 1);
    add(0x1f168, Width::longword, 0x50000); add(0x1f974, Width::longword, 0x5187f);
    add(0x1f98c, Width::byte, 0); add(0x1f98e, Width::byte, 0);
    add(0x1f99c, Width::longword, 0x1f46e); add(0x1f9a0, Width::longword, 1);
    add(0x1f96c, Width::longword, 0x1f964); add(0x1f970, Width::longword, 0x1f8ec);
    assert(memory.apply(setup).accepted);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    DeuterosAmigaProductionStatusLayoutReturnEon layout;
    layout.accepted = layout.eon_applied = true;
    layout.generation = layout.selection_sequence = layout.host_event_count = 1;
    layout.branch = DeuterosAmigaProductionStatusLayoutBranchEon::indexed;
    layout.status_word = 1; layout.descriptor = 0x197c2;
    layout.cursor = 0x5187f; layout.stop_before_address = 0x24dd0;
    const auto entry = advance_deuteros_amiga_production_status_indexed_text_entry(layout, display, memory);
    const auto call = advance_deuteros_amiga_production_status_indexed_first_glyph_call(entry, display, memory);
    const auto first = advance_deuteros_amiga_production_status_indexed_first_glyph_render(call, display, memory);
    assert(first.accepted);
    auto damaged = memory;
    const auto byte = read(damaged, 0x1ff7c, 1);
    assert(byte && damaged.apply({"indexed-word-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ff7c}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_amiga_production_status_indexed_word_return(first, display, damaged).accepted);
    assert(damaged.revision() == revision);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    assert(font && fg && bg);
    const auto word = advance_deuteros_amiga_production_status_indexed_word_return(first, display, memory);
    assert(word.accepted && word.eon_rendered && word.stream_next == 0x40cbe && word.stop_before_address == 0x1ffc0);
    assert(read(memory, 0x1f974, 4) == 0x51883);
    const char glyphs[] = {'o', 'n', 'e'};
    for (std::uint32_t column = 0; column < 3; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = (*font)[(glyphs[column] - 0x20U) * 8U + row];
                const auto expected = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                assert(read(memory, 0x51880 + column + row * 0x28U + plane * 0x1f40U, 1)
                    == static_cast<unsigned>(expected));
            }
    assert(!advance_deuteros_amiga_production_status_indexed_word_return(first, display, memory).accepted);
}
} // namespace eon::test
