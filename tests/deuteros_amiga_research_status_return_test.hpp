#pragma once

#include "engine/deuteros_amiga_research_status_return_eon.hpp"
#include "deuteros_amiga_research_status_none_test.hpp"
#include "deuteros_amiga_research_status_after_none_test.hpp"
#include "deuteros_amiga_research_after_none_marker_test.hpp"
#include "deuteros_amiga_research_marker_text_test.hpp"

#include <cassert>
#include <stdexcept>

namespace eon::test {

// The caller supplies owned pre-prefix memory. All effects remain on copies.
inline void check_deuteros_amiga_research_status_return(
    const DeuterosAmigaResearchBufferBlitEon& blit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    const auto prefix = advance_deuteros_amiga_research_status_prefix_eon(blit, graphics, next, "-return-test");
    if (!prefix.accepted) throw std::runtime_error(prefix.error);
    const auto rendered = advance_deuteros_amiga_research_status_render_eon(prefix, graphics, next, "-return-test");
    if (!rendered.accepted) throw std::runtime_error(rendered.error);
    const auto before = next.checksum();
    auto stale = rendered;
    ++stale.generation;
    const auto rejected = advance_deuteros_amiga_research_status_return_eon(prefix, stale, graphics, next);
    assert(!rejected.accepted && next.checksum() == before);
    const auto result = advance_deuteros_amiga_research_status_return_eon(prefix, rendered, graphics, next);
    if (!result.accepted) throw std::runtime_error("Deuteros Research status return fixture: " + result.error);
    const auto selected = read(memory, 0x19dff, 1);
    assert(selected && *selected <= 16);
    assert(result.eon_resolved && !result.original_execution_observed
        && result.generation == blit.generation && result.selection_sequence == blit.selection_sequence
        && result.selected_record == (*selected ? 0x19e54U + (*selected - 1U) * 0x28U : 0U)
        && result.stop_before_address == (*selected ? 0x252b8U : 0x252c6U)
        && read(next, 0x1f98c, 1) == 0);
    std::uint32_t count = 0;
    for (std::uint32_t bar = 0; bar < 16; ++bar) {
        const auto address = 0x19e54U + (bar / 2U) * 0x28U + (bar % 2U) * 0x280U;
        const auto progress = read(memory, address + 2U, 1);
        assert(progress);
        if (*progress) ++count;
    }
    assert(result.rendered_bars == count);
    if (!*selected) {
        const auto zero = advance_deuteros_amiga_research_status_zero_return_eon(result, graphics, next);
        if (!zero.accepted) throw std::runtime_error(zero.error);
        check_deuteros_research_status_none(zero, graphics, next);
        const auto none = advance_deuteros_research_status_none(zero, graphics, next);
        if (!none.accepted) throw std::runtime_error(none.error);
        check_deuteros_research_after_none(none, graphics, next);
        check_deuteros_research_after_none_marker(none, graphics, next);
        check_deuteros_research_marker_text_after_none(none, graphics, next);
    }
}

} // namespace eon::test
