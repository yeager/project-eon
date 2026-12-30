#pragma once

#include "engine/deuteros_amiga_research_status_marker_glyph_eon.hpp"
#include <cassert>

namespace eon::test {
// Supply the owned marker checkpoint and its unmodified live memory.
inline void check_deuteros_research_marker_line(const DeuterosAmigaResearchStatusMarkerEon& marker,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    const auto saved = deuteros_action_button_detail::read(next, 0x1f978, 4);
    assert(saved && *saved >= graphics.display_base
        && static_cast<std::uint64_t>(*saved) + 0x140U < static_cast<std::uint64_t>(graphics.display_base) + 0x1f40U);
    auto stale = marker;
    ++stale.generation;
    const auto checksum = next.checksum();
    assert(!advance_deuteros_research_marker_line(stale, graphics, next).accepted && next.checksum() == checksum);
    const auto result = advance_deuteros_research_marker_line(marker, graphics, next);
    assert(result.accepted && result.cursor == *saved + 0x140U && result.next_glyph == marker.stream + 8U
        && result.stop_before_address == 0x1fa08);
    assert(deuteros_action_button_detail::read(next, 0x1f978, 4) == result.cursor
        && deuteros_action_button_detail::read(next, 0x1f974, 4) == result.cursor);
}
} // namespace eon::test
