#pragma once

#include "engine/deuteros_amiga_research_hover_loop_eon.hpp"

#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_research_hover_loop(
    const DeuterosAmigaResearchSelectorEon& selected, const DeuterosAmigaHoverTextEonCheckpoint& text,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    const auto checksum = next.checksum();
    auto stale = text;
    ++stale.selection_sequence;
    assert(!advance_deuteros_amiga_research_hover_loop(selected, stale, next).accepted);
    assert(next.checksum() == checksum);
    auto damaged = memory;
    const auto opcode = read(damaged, 0x1fbae, 1);
    assert(opcode);
    assert(damaged.apply({"test-research-hover-return-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1fbae},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *opcode ^ 1U}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_research_hover_loop(selected, text, damaged).accepted);
    assert(damaged.checksum() == damaged_checksum);
    const auto loop = advance_deuteros_amiga_research_hover_loop(selected, text, next);
    assert(loop.accepted && loop.generation == selected.generation
        && loop.selection_sequence == selected.selection.sequence
        && loop.host_event_count == selected.host_event_count);
    assert(loop.stop_before_address == 0x405b6 || loop.stop_before_address == 0x405d0
        || loop.stop_before_address == 0x40638 || loop.stop_before_address == 0x40574);
    if (loop.queue_empty) assert(loop.stop_before_address == 0x40574 && read(next, 0x1eed6, 2) == 0);
    if (loop.timer_reset) assert(read(next, 0x40414, 2) == selected.selection.mouse_x
        && read(next, 0x40410, 4) == 0);
}

inline void check_deuteros_amiga_research_hover_click(
    const DeuterosAmigaResearchHoverLoopEon& loop, const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto next_hit = hit;
    const auto checksum = next.checksum();
    auto stale = input;
    stale.checkpoint.host_event_count = loop.host_event_count;
    assert(!advance_deuteros_amiga_research_hover_click(loop, selected, event, stale, next_hit,
        profile, stage, destination, next).accepted);
    assert(next.checksum() == checksum && next_hit.last_sequence() == hit.last_sequence());
    const auto click = advance_deuteros_amiga_research_hover_click(loop, selected, event, input, next_hit,
        profile, stage, destination, next);
    assert(click.accepted && click.button.eon_applied && !click.button.original_execution_observed
        && click.button.host_event_count == input.checkpoint.host_event_count);
    if (click.dispatch) assert(click.dispatch->stop_before_address == 0x2238e
        && !click.dispatch->original_action_call_executed);
}
} // namespace eon::test
