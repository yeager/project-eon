#pragma once

#include "engine/deuteros_amiga_research_selector_eon.hpp"

#include <cassert>

namespace eon::test {
// Invoke before the selector runs, with the real release and hit service.
inline void check_deuteros_amiga_research_selector(
    const DeuterosAmigaResearchInputWaitEon& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    auto next_hit = hit;
    const auto checksum = next.checksum();
    auto invalid = input;
    invalid.waiting_for_release = true;
    assert(!advance_deuteros_amiga_research_selector(invalid, next_hit, profile, stage, destination, next).accepted);
    assert(next.checksum() == checksum && next_hit.last_sequence() == hit.last_sequence());
    const auto selected = advance_deuteros_amiga_research_selector(input, next_hit, profile, stage, destination, next);
    assert(selected.accepted && selected.generation == input.generation
        && selected.host_event_count == input.host_event_count
        && selected.previous_selection_sequence == input.selection_sequence
        && selected.selection.sequence == hit.last_sequence() + 1U
        && selected.selection.mouse_x == read(next, 0x1ffc8, 2)
        && selected.selection.mouse_y == read(next, 0x1ffce, 2));
    auto continuation = next;
    if (selected.selection.selector_changed && selected.selection.selector_identity) {
        // The highlight can stop at an unadmitted graphics or source boundary.
        const auto highlight = advance_deuteros_amiga_research_selector_highlight(
            selected, DeuterosAmigaGraphicsEonCheckpoint{}, continuation);
        assert(!highlight.accepted && continuation.checksum() == next.checksum());
    } else if (!selected.selection.selector_changed) {
        const auto returned = advance_deuteros_amiga_research_selector_return(selected, continuation);
        if (returned.accepted) assert(returned.checkpoint.eon_applied
            && !returned.checkpoint.original_execution_observed);
    }
}

// Explicit test conditions exercise the alternate branch with the owned code.
inline void check_deuteros_amiga_research_alternate_dispatch(
    const DeuterosAmigaResearchInputWaitEon& input, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    const auto seeded = next.apply({"test-research-alternate-input", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222a2},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}}});
    assert(seeded.accepted);
    auto alternate = input;
    alternate.waiting_for_release = false; alternate.stop_before_address = 0x223bc; alternate.input_word = 2;
    const auto dispatch = advance_deuteros_amiga_research_alternate_dispatch(alternate, next);
    assert(dispatch.accepted && dispatch.target == 0x36a8c && dispatch.return_address == 0x223de
        && dispatch.stop_before_address == 0x223dc && read(next, 0x3f77c, 2) == 0
        && read(next, 0x20a13, 1) == 0);
}
} // namespace eon::test
