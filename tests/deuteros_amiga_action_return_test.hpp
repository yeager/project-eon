#pragma once

#include "engine/runtime_host.hpp"
#include "deuteros_amiga_action_input_return_test.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_action_return(eon::RuntimeHost& host) {
    using namespace eon;
    const auto chain = host.deuteros_amiga_title_dependency_chain_checkpoint();
    const auto memory = host.native_runtime_memory_checkpoint();
    assert(chain && memory && chain->native_callback_action_return);
    const auto& returned = *chain->native_callback_action_return;
    const bool english = returned.stream_address == 0x1d0b5;
    const bool french = returned.stream_address == 0x1d18e;
    assert(returned.eon_applied && !returned.original_execution_observed
        && (english || french || returned.stream_address == 0x1d1a4) && returned.blank_count == 18
        && returned.stop_before_address == 0x1ff08);
    assert(chain->native_callback_action_packed_text);
    const auto& packed = *chain->native_callback_action_packed_text;
    const std::uint32_t glyph_count = french ? 5U : 4U;
    assert(packed.eon_rendered && !packed.original_execution_observed
        && packed.position == returned.cursor && packed.cursor_after == returned.cursor + glyph_count
        && packed.continuation_cursor == returned.cursor + glyph_count + 1U && packed.glyph_count == glyph_count
        && packed.source_offset == (french ? 0x15958U : 98776U) && packed.source_size == 4
        && packed.text_key == (french ? "deuteros.amiga.title.earth-french" : "deuteros.amiga.title.earth")
        && packed.stop_before_address == 0x1fb9a && packed.next_index >= 0xf0 && packed.next_index <= 0xf2);
    assert(chain->native_callback_action_label);
    const auto& label = *chain->native_callback_action_label;
    assert(label.eon_rendered && !label.original_execution_observed
        && label.position == packed.continuation_cursor && label.stop_before_address == 0x1f3e0);
    const auto original_surface = host.deuteros_amiga_title_planar_surface();
    assert(original_surface);
    for (const auto& language : {"en", "sv"}) {
        const auto translator = Translator::from_language(language);
        const auto localized = host.deuteros_amiga_localized_initializer_title_surface(language, translator);
        assert(localized && localized->text_overlays.size() == (french || std::string_view(language) == "sv" ? 2U : 1U));
        const auto& overlay = localized->text_overlays.front();
        assert(overlay.utf8 == (std::string_view(language) == "sv" ? "Jorden" : "Earth")
            && overlay.width == glyph_count * 8U && overlay.height == 8);
    }
    const auto unchanged = host.deuteros_amiga_title_planar_surface();
    assert(unchanged && unchanged->rgba == original_surface->rgba && unchanged->text_overlays.empty());
    const auto read = [&](std::uint32_t address) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address};
        const auto cell = std::lower_bound(memory->initialized_bytes.begin(),
            memory->initialized_bytes.end(), location,
            [](const auto& item, const auto& target) { return item.location < target; });
        assert(cell != memory->initialized_bytes.end() && cell->location == location);
        return cell->value;
    };
    assert(read(0x1be86) == 1 && read(0x1c5da) == (english ? 0x0c : 0x0d)
        && read(0x1c5db) == (english ? 0x33 : french ? 0x0c : 0x22));
    // Selected entries are copied from disk; English uses its resident stream.
    if (!english)
        for (std::uint32_t i = 0; i < 14; ++i)
            assert(read(returned.stream_address + i) == read((french ? 0x279ccU : 0x2a262U) + i));
    const auto longword = [&](std::uint32_t address) {
        std::uint32_t value = 0;
        for (std::uint32_t i = 0; i < 4; ++i) value = (value << 8U) | read(address + i);
        return value;
    };
    assert(longword(0x1be88) == (0x80000000U | read(0x19d48)));
    assert(longword(0x1be8c) == 0xf0U + (read(0x19d1a) == 0 ? 1U + (read(0x19d48) != 0 ? 1U : 0U) : 0U));
    for (std::uint32_t column = 0; column <= glyph_count; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                {
                    constexpr std::array<std::uint8_t, 6> french_glyphs{'T', 'e', 'r', 'r', 'e', ' '};
                    constexpr std::array<std::uint8_t, 5> german_glyphs{'E', 'r', 'd', 'e', ' '};
                    const auto glyph = french ? french_glyphs[column] : german_glyphs[column];
                    const auto bits = read(0x1f46eU + (glyph - 0x20U) * 8U + row);
                    const auto background = read(0x1f8edU + plane * 2U);
                    const auto foreground = read(0x1f965U + plane * 2U);
                    const auto expected = (background & static_cast<std::uint8_t>(~bits)) | (foreground & bits);
                    assert(read(returned.cursor + column + row * 0x28U + plane * 0x1f40U) == expected);
                }
    test_deuteros_amiga_action_input_return(host);
}
