#pragma once

#include "engine/deuteros_amiga_production_status_empty_render_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_empty_render(
    const eon::DeuterosAmigaProductionStatusLayoutReturnEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    const auto stream = advance_deuteros_amiga_production_status_empty_stream(previous, memory);
    if (previous.branch != DeuterosAmigaProductionStatusLayoutBranchEon::empty) {
        assert(!stream.accepted && memory.checksum() == checksum);
        return;
    }
    if (!stream.accepted) throw std::runtime_error("Production none stream: " + stream.error);
    auto invalid = stream;
    invalid.stream++;
    assert(!advance_deuteros_amiga_production_status_empty_render(invalid, previous, graphics, memory).accepted);
    assert(memory.checksum() == checksum);
    const auto language = read(memory, 0x1c5da, 2);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!language || !font || !fg || !bg) throw std::runtime_error("Production none fixture is unowned");
    const auto length = *language == 0x0c33 ? 8U : 5U;
    const auto text = memory.read_linear_range(stream.stream, length);
    if (!text) throw std::runtime_error("Production none source is unowned");
    // The French $7d glyph shares the six lower rows of e and differs
    // only in the two accent rows in the hash-bound font.
    for (std::size_t row = 2; row < 8; ++row)
        assert((*font)[(0x7dU - 0x20U) * 8U + row] == (*font)[('e' - 0x20U) * 8U + row]);
    const auto result = advance_deuteros_amiga_production_status_empty_render(stream, previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production none render: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed && result.glyph_count == length
        && result.text_key == (*language == 0x0c33 ? "deuteros.amiga.production.status-none"
            : *language == 0x0d0c ? "deuteros.amiga.production.status-none-french"
                                  : "deuteros.amiga.production.status-none-german")
        && result.cursor_after == previous.cursor + length && result.stop_before_address == 0x24dfa
        && read(memory, 0x1f974, 4) == result.cursor_after);
    for (std::uint32_t column = 0; column < length; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = (*font)[((*text)[column] - 0x20U) * 8U + row];
                const auto expected = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                assert(read(memory, previous.cursor + column + row * 0x28U + plane * 0x1f40U, 1)
                    == static_cast<std::uint32_t>(expected));
            }
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_empty_render(stream, previous, graphics, memory).accepted);
    assert(memory.checksum() == after && live.checksum() == checksum);
}
