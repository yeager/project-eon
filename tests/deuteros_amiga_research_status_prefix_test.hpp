#pragma once

#include "engine/deuteros_amiga_research_status_prefix_eon.hpp"

#include <cassert>

namespace eon::test {

// Use a private copy of the actual live state. No status values are injected.
inline void check_deuteros_amiga_research_status_prefix(
    const DeuterosAmigaResearchBufferBlitEon& blit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    for (const bool second : {false, true}) {
        const auto one = deuteros_amiga_research_status_color_eon(1, second, false);
        const auto partial = deuteros_amiga_research_status_color_eon(2, second, true);
        const auto full = deuteros_amiga_research_status_color_eon(100, second, true);
        const auto unselected = deuteros_amiga_research_status_color_eon(100, second, false);
        assert(one.command == 13 && one.selected_color == 1);
        assert(partial.command == 14 && partial.selected_color == (second ? 3 : 2));
        assert(full.command == 14 && full.selected_color == 3);
        assert(unselected.command == 10);
    }
    auto next = memory;
    auto stale = blit;
    ++stale.generation;
    const auto rejected = advance_deuteros_amiga_research_status_prefix_eon(stale, graphics, next, "-test");
    assert(!rejected.accepted && next.checksum() == memory.checksum());
    const auto status = advance_deuteros_amiga_research_status_prefix_eon(blit, graphics, next, "-test");
    assert(status.accepted && status.eon_resolved && !status.original_execution_observed
        && status.generation == blit.generation && status.selection_sequence == blit.selection_sequence
        && status.status_pointer == 0x19dfc
        && (status.stop_before_address == 0x251d0 || status.stop_before_address == 0x25214)
        && (status.color_command == 10 || status.color_command == 12 || status.color_command == 14));
}

} // namespace eon::test
