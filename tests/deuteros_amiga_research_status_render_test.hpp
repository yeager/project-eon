#pragma once

#include "engine/deuteros_amiga_research_status_render_eon.hpp"

#include <cassert>
#include <stdexcept>

namespace eon::test {

inline void check_deuteros_amiga_research_status_render(
    const DeuterosAmigaResearchStatusPrefixEon& prefix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto stale = prefix;
    ++stale.generation;
    const auto rejected = advance_deuteros_amiga_research_status_render_eon(stale, graphics, next);
    assert(!rejected.accepted && next.checksum() == memory.checksum());
    const auto result = advance_deuteros_amiga_research_status_render_eon(prefix, graphics, next);
    if (!result.accepted) throw std::runtime_error("Deuteros Research status render fixture: " + result.error);
    assert(result.accepted && result.eon_rendered && !result.original_execution_observed);
    const auto word = prefix.stop_before_address == 0x251d0 ? prefix.saved_d0 : prefix.saved_d1;
    const auto cursor = graphics.display_base + (word & 0xffU) * 0xa0U + (word >> 8U);
    assert(result.cursor == cursor && result.cursor_after == cursor + 1U
        && result.foreground == 0x1f8ecU + prefix.color_command * 8U
        && result.stop_before_address == (prefix.stop_before_address == 0x251d0 ? 0x251deU : 0x25222U));
    const auto font = memory.read_linear_range(0x1f646, 8);
    const auto masks = memory.read_linear_range(result.foreground, 8);
    assert(font && masks);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            const auto actual = next.read_linear_range(address, 1);
            assert(old && actual && (*actual)[0] == static_cast<std::uint8_t>(
                ((*old)[0] & static_cast<std::uint8_t>(~(*font)[row]))
                | ((*masks)[plane * 2U + 1U] & (*font)[row])));
        }
}

} // namespace eon::test
