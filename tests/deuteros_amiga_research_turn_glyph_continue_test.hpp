#pragma once

#include "engine/deuteros_amiga_research_turn_glyph_continue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_glyph_continue(const NativeRuntimeMemory& original,
    std::span<const std::uint8_t> german_table, std::span<const std::uint8_t> german_stream) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    for (const auto language : {0x0c33U, 0x0d22U}) {
        auto memory = original;
        NativeRuntimeEffectBatch setup{"research-continue-fixture", true, {}};
        const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        put(0x22d34, Width::word, 5); put(0x19d24, Width::longword, 0x19dfc); put(0x19dfc, Width::word, 0);
        put(0x1f98e, Width::byte, 0); put(0x1f168, Width::longword, 0x50000);
        put(0x1f97c, Width::longword, 0x1c482); put(0x1f99c, Width::longword, 0x1f46e);
        put(0x1f9a0, Width::longword, 1); put(0x1c5da, Width::word, language);
        if (language == 0x0d22) {
            assert(german_table.size() == 2 && german_stream.size() == 6);
            for (std::size_t i = 0; i < german_table.size(); ++i)
                put(0x1c516U + static_cast<std::uint32_t>(i), Width::byte, german_table[i]);
            for (std::size_t i = 0; i < german_stream.size(); ++i)
                put(0x1caf3U + static_cast<std::uint32_t>(i), Width::byte, german_stream[i]);
        }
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
        auto invalid = first;
        invalid.next_stream = invalid.stream;
        const auto revision = memory.revision();
        assert(!advance_deuteros_research_turn_glyph_continue(invalid, display, memory).accepted
            && memory.revision() == revision);
        auto next = advance_deuteros_research_turn_glyph_continue(first, display, memory);
        const unsigned length = language == 0x0d22 ? 5U : 8U;
        for (unsigned index = 1; index < length; ++index) {
            assert(next.accepted && !next.terminated && next.glyph == read(memory, first.stream + index, 1)
                && next.cursor == 0x5186dU + index && next.cursor_after == next.cursor + 1U
                && next.stop_before_address == 0x1fac6);
            next = advance_deuteros_research_turn_glyph_continue(next, display, memory);
        }
        assert(next.accepted && next.terminated && next.glyph == 0 && next.stop_before_address == 0x1fa26
            && next.cursor_after == 0x5186dU + length && read(memory, 0x1f974, 4) == next.cursor_after);
        assert(!advance_deuteros_research_turn_glyph_continue(next, display, memory).accepted);
    }
}
} // namespace eon::test
