#pragma once

#include "engine/deuteros_amiga_research_turn_text_projection_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_text_projection(const NativeRuntimeMemory& original,
    std::span<const std::uint8_t> german_table, std::span<const std::uint8_t> german_stream) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    for (const auto language : {0x0c33U, 0x0d22U}) {
        auto memory = original;
        NativeRuntimeEffectBatch setup{"research-projection-fixture", true, {}};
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
        assert(first.accepted && !deuteros_research_turn_text_projection(display, memory));
        auto next = advance_deuteros_research_turn_glyph_continue(first, display, memory);
        for (unsigned i = 0; next.accepted && !next.terminated && i < 8; ++i)
            next = advance_deuteros_research_turn_glyph_continue(next, display, memory);
        assert(next.accepted && next.terminated);
        const auto projection = deuteros_research_turn_text_projection(display, memory);
        assert(projection && projection->position == 0x5186d
            && projection->glyph_count == (language == 0x0d22 ? 5U : 8U)
            && projection->source_offset == (language == 0x0d22 ? 0x162f1U : 0x77ab0U)
            && projection->text_key == (language == 0x0d22
                ? "deuteros.amiga.production.status-none-german" : "deuteros.amiga.production.status-none"));
        auto later = memory;
        assert(later.apply({"research-projection-later-cursor", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword,
                NativeRuntimeByteOrder::big_endian, 0x50486},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword,
                NativeRuntimeByteOrder::big_endian, 0x1f95c},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword,
                NativeRuntimeByteOrder::big_endian, 0x1f954}}}).accepted);
        const auto after_redraw = deuteros_research_turn_text_projection(display, later);
        assert(after_redraw && after_redraw->position == projection->position
            && after_redraw->text_key == projection->text_key);
        auto damaged = memory;
        const auto pixel = read(damaged, 0x5186d, 1);
        assert(pixel && damaged.apply({"projection-damaged-pixel", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x5186d}, Width::byte,
            NativeRuntimeByteOrder::big_endian, *pixel ^ 1U}}}).accepted);
        assert(!deuteros_research_turn_text_projection(display, damaged));
    }
}
} // namespace eon::test
