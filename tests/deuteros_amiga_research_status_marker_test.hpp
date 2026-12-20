#pragma once

#include "engine/deuteros_amiga_research_status_marker_eon.hpp"

#include <cassert>
#include <stdexcept>

namespace eon::test {

// Replay the admitted prefix on a private copy of the live Research state.
inline void check_deuteros_amiga_research_status_marker(
    const DeuterosAmigaResearchBufferBlitEon& blit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    const auto prefix = advance_deuteros_amiga_research_status_prefix_eon(blit, graphics, next, "-marker-test");
    if (!prefix.accepted) throw std::runtime_error(prefix.error);
    const auto render = advance_deuteros_amiga_research_status_render_eon(prefix, graphics, next, "-marker-test");
    if (!render.accepted) throw std::runtime_error(render.error);
    const auto returned = advance_deuteros_amiga_research_status_return_eon(prefix, render, graphics, next);
    if (!returned.accepted) throw std::runtime_error(returned.error);
    if (!returned.selected_record) return;
    const auto copied = advance_deuteros_amiga_research_status_blit_eon(returned, graphics, next);
    if (!copied.accepted) throw std::runtime_error(copied.error);
    const auto before = next.checksum();
    auto stale = copied;
    ++stale.generation;
    assert(!advance_deuteros_amiga_research_status_marker_eon(stale, graphics, next).accepted);
    assert(next.checksum() == before);
    const auto marker = advance_deuteros_amiga_research_status_marker_eon(copied, graphics, next);
    if (!marker.accepted) throw std::runtime_error("Deuteros Research status marker: " + marker.error);
    using namespace deuteros_action_button_detail;
    assert(marker.eon_applied && !marker.original_execution_observed
        && marker.generation == blit.generation && marker.selection_sequence == blit.selection_sequence
        && marker.record == returned.selected_record && marker.stream == 0x1cd88
        && marker.next_glyph == 0x1cd8f && marker.cursor == 0x259e7
        && marker.foreground == 0x1f954 && marker.background == 0x1f8ec
        && marker.stop_before_address == 0x1fa08);
    assert(read(next, 0x1f974, 4) == marker.cursor && read(next, 0x1f96c, 4) == marker.foreground
        && read(next, 0x1f970, 4) == marker.background && read(next, 0x1f98c, 1) == 0);
}

} // namespace eon::test
