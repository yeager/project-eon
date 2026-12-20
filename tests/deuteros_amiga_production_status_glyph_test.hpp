#pragma once

#include "engine/deuteros_amiga_production_status_glyph_eon.hpp"
#include "deuteros_amiga_production_status_spacing_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_glyph(
    const eon::DeuterosAmigaProductionStatusControlEon& control,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = control;
    invalid.stream_next++;
    assert(!advance_deuteros_amiga_production_status_glyph(invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    const auto font = memory.read_linear_range(0x1f46e, 8);
    const auto foreground = memory.read_linear_range(control.foreground, 8);
    const auto background = memory.read_linear_range(control.background, 8);
    const auto neighbour = memory.read_linear_range(control.cursor + 1U, 1);
    if (!font || !foreground || !background || !neighbour)
        throw std::runtime_error("Production status glyph fixture is unowned");
    const auto glyph = advance_deuteros_amiga_production_status_glyph(control, graphics, memory);
    if (!glyph.accepted) throw std::runtime_error("Production status glyph fixture: " + glyph.error);
    assert(glyph.eon_rendered && !glyph.original_execution_observed && glyph.stream_next == control.stream_next + 1U
        && glyph.cursor_after == control.cursor + 1U && glyph.stop_before_address == 0x1fa08
        && read(memory, 0x1f974, 4) == glyph.cursor_after
        && memory.read_linear_range(control.cursor + 1U, 1) == neighbour);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto pixel = read(memory, control.cursor + row * 0x28U + plane * 0x1f40U, 1);
            const auto bits = (*font)[row];
            const auto expected = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                | ((*foreground)[plane * 2U + 1U] & bits);
            assert(pixel && *pixel == static_cast<std::uint32_t>(expected));
        }
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_glyph(control, graphics, memory).accepted
        && memory.checksum() == after);
    test_deuteros_amiga_production_status_spacing(glyph, graphics, memory);
}
