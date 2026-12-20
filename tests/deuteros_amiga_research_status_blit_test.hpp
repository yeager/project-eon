#pragma once

#include "engine/deuteros_amiga_research_status_blit_eon.hpp"
#include "deuteros_amiga_research_status_marker_glyph_test.hpp"

#include <cassert>
#include <stdexcept>

namespace eon::test {

// Run on a private copy of the owned state after the first Research blit.
inline void check_deuteros_amiga_research_status_blit(
    const DeuterosAmigaResearchBufferBlitEon& blit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    const auto prefix = advance_deuteros_amiga_research_status_prefix_eon(blit, graphics, next, "-blit-test");
    if (!prefix.accepted) throw std::runtime_error(prefix.error);
    const auto render = advance_deuteros_amiga_research_status_render_eon(prefix, graphics, next, "-blit-test");
    if (!render.accepted) throw std::runtime_error(render.error);
    const auto returned = advance_deuteros_amiga_research_status_return_eon(prefix, render, graphics, next);
    if (!returned.accepted) throw std::runtime_error(returned.error);
    if (!returned.selected_record) return; // The source branches around the blit.
    const auto before = next.checksum();
    auto stale = returned;
    ++stale.generation;
    assert(!advance_deuteros_amiga_research_status_blit_eon(stale, graphics, next).accepted);
    assert(next.checksum() == before);
    const auto source = next.read_linear_range(0x256c0, 0x3640);
    assert(source);
    const auto copied = advance_deuteros_amiga_research_status_blit_eon(returned, graphics, next);
    if (!copied.accepted) throw std::runtime_error(copied.error);
    assert(copied.eon_copied && !copied.original_execution_observed
        && copied.generation == blit.generation && copied.selection_sequence == blit.selection_sequence
        && copied.selected_record == returned.selected_record && copied.source == 0x256c0
        && copied.destination == graphics.display_base + 0x3c6
        && copied.copied_bytes == 0x3640 && copied.stop_before_address == 0x252c2);
    std::size_t cursor = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 124; ++row) {
            const auto actual = next.read_linear_range(copied.destination + plane * 0x1f40U + row * 0x28U, 28);
            assert(actual);
            for (const auto value : *actual) assert(value == (*source)[cursor++]);
        }
    assert(cursor == source->size());
    const auto marker = advance_deuteros_amiga_research_status_marker_eon(copied, graphics, next);
    if (!marker.accepted) throw std::runtime_error(marker.error);
    const auto saved = deuteros_action_button_detail::read(next, 0x1f978, 4);
    const bool owned_line = saved && *saved >= graphics.display_base
        && static_cast<std::uint64_t>(*saved) + 0x140U < static_cast<std::uint64_t>(graphics.display_base) + 0x1f40U;
    if (owned_line) {
        check_deuteros_research_marker_line(marker, graphics, next);
    } else {
        // $1fb00 does not save $1f978. This replay may lack a prior $07
        // or $08. Require rejection, then exercise the control on an
        // explicitly supplied line-position fixture.
        const auto checksum = next.checksum();
        assert(!advance_deuteros_research_marker_line(marker, graphics, next).accepted);
        assert(next.checksum() == checksum);
        auto fixture = next;
        assert(fixture.apply({"test-research-marker-line-fixture", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f978},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            graphics.display_base + 0x100U}}}).accepted);
        check_deuteros_research_marker_line(marker, graphics, fixture);
    }
}

} // namespace eon::test
