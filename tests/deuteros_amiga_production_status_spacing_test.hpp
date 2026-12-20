#pragma once

#include "engine/deuteros_amiga_production_status_spacing_eon.hpp"
#include "deuteros_amiga_production_status_position_return_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_spacing(
    const eon::DeuterosAmigaProductionStatusGlyphEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = previous;
    ++invalid.stream_next;
    assert(!advance_deuteros_amiga_production_status_spacing(invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    const auto foreground_address = read(memory, 0x1f96c, 4), background_address = read(memory, 0x1f970, 4);
    if (!foreground_address || !background_address) throw std::runtime_error("Production spacing palette is unowned");
    const auto font = memory.read_linear_range(0x1f46e, 8);
    const auto foreground = memory.read_linear_range(*foreground_address, 8);
    const auto background = memory.read_linear_range(*background_address, 8);
    if (!font || !foreground || !background) throw std::runtime_error("Production spacing source is unowned");
    const auto spacing = advance_deuteros_amiga_production_status_spacing(previous, graphics, memory);
    if (!spacing.accepted) throw std::runtime_error("Production spacing fixture: " + spacing.error);
    assert(spacing.eon_rendered && !spacing.original_execution_observed && spacing.glyph_count == 9
        && spacing.stream_next == 0x1ce35 && spacing.cursor_after == previous.cursor_after + 9U
        && read(memory, 0x1f974, 4) == spacing.cursor_after);
    for (std::uint32_t column = 0; column < 9; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto pixel = read(memory, previous.cursor_after + column + row * 0x28U + plane * 0x1f40U, 1);
                const auto bits = (*font)[row];
                const auto expected = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*foreground)[plane * 2U + 1U] & bits);
                assert(pixel && *pixel == static_cast<std::uint32_t>(expected));
            }
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_spacing(previous, graphics, memory).accepted
        && memory.checksum() == after);
    test_deuteros_amiga_production_status_position_return(spacing, graphics, memory);
}
