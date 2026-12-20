#pragma once

#include "engine/deuteros_amiga_research_hover_action_eon.hpp"

#include <cassert>

// Private fixture: the selector runs against a copy of the loaded title state.
// Coordinates are test input, not a claim that the host delivered a click.
inline void test_deuteros_amiga_research_dispatch(
    std::span<const std::uint8_t> stage,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    eon::NativeRuntimeMemory memory) {
    using namespace eon;
    const auto coordinates = memory.apply({"test-deuteros-research-coordinates", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 48},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 136}}});
    assert(coordinates.accepted);
    DeuterosAmigaTitleHitSelectionEonCompatibilityService hit(1);
    const auto selection = hit.advance(1, 0x223f0, profile, stage, 0x13000, memory);
    assert(selection.accepted && selection.outcome
        && selection.outcome->map_slot == 7 && selection.outcome->selector_index == 16
        && selection.outcome->selector_identity == 12 && !selection.outcome->dispatch_target);
    const auto resolved = resolve_deuteros_amiga_research_dispatch_eon(*selection.outcome, stage, memory);
    assert(resolved.accepted && resolved.table_entry == 0x212f0 && resolved.target == 0x255c0
        && resolved.call == 0x2238e && resolved.return_address == 0x22390
        && !resolved.original_execution_observed);

    auto other = *selection.outcome;
    other.selector_index = 15;
    assert(!resolve_deuteros_amiga_research_dispatch_eon(other, stage, memory).accepted);
    auto corrupted = memory;
    const auto changed = corrupted.apply({"test-deuteros-research-corrupt-target", true, {{
        1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x255c0},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    assert(changed.accepted);
    assert(!resolve_deuteros_amiga_research_dispatch_eon(*selection.outcome, stage, corrupted).accepted);

    // A selector alone is insufficient to synthesize a physical button press.
    DeuterosAmigaEarthCityReleasedSelectorEonResult released;
    released.accepted = true;
    released.generation = 1;
    released.host_event_count = 1;
    released.selection = *selection.outcome;
    const auto rejected = advance_deuteros_amiga_research_released_click_eon(
        released, {}, {}, hit, stage, memory);
    assert(!rejected.accepted && rejected.error == "Deuteros Research click lacks a later owned host event"
        && hit.last_sequence() == 1);
    auto detached = released;
    ++detached.selection.sequence;
    const auto stale = advance_deuteros_amiga_research_released_click_eon(
        detached, {}, {}, hit, stage, memory);
    assert(!stale.accepted && stale.error.starts_with("Deuteros Research click does not match the owned selector receipt")
        && hit.last_sequence() == 1);

    // Real hit-map and source code, with explicitly controlled host receipts
    // and idle state. Exercise the same motion and click handoff as runtime.
    NativeRuntimeEffectBatch state{"research-hover-handoff-state", true, {}};
    for (const auto& [address, value] : {
        std::pair{0x1ffd4U, 0U}, {0x1ffd5U, 0U}, {0x1eed6U, 0U}, {0x1eed7U, 0U},
        {0x222beU, 0U}, {0x3f752U, 0U}, {0x1c396U, 0U}, {0x1ffd8U, 0U},
        {0x1ffd9U, 0U}})
        state.effects.push_back({state.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    assert(memory.apply(state).accepted);
    DeuterosAmigaResearchSelectorEon current;
    current.accepted = true; current.generation = 1; current.host_event_count = 1;
    current.selection = *selection.outcome;
    const auto loop_for = [](const DeuterosAmigaResearchSelectorEon& selected) {
        DeuterosAmigaResearchHoverLoopEon loop;
        loop.accepted = loop.queue_empty = true; loop.stop_before_address = 0x40574;
        loop.generation = selected.generation; loop.selection_sequence = selected.selection.sequence;
        loop.host_event_count = selected.host_event_count;
        return loop;
    };
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    for (const auto& [x, y, count, identity] : {
        std::tuple{32U, 72U, 2U, 4U}, std::tuple{64U, 136U, 3U, 12U}}) {
        DeuterosAmigaInputDeviceEonResult input;
        input.accepted = true; input.checkpoint.generation = 1;
        input.checkpoint.host_event_count = count; input.checkpoint.last_event_code = 0xff;
        input.checkpoint.last_mouse_x = static_cast<std::uint16_t>(x);
        input.checkpoint.last_mouse_y = static_cast<std::uint16_t>(y);
        const auto moved = advance_deuteros_amiga_research_hover_motion(loop_for(current), current,
            {Kind::mouse_motion, 0, 0, 0, static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), false},
            input, hit, profile, stage, 0x13000, memory);
        assert(moved.accepted && moved.selection.selector_identity == identity
            && hit.last_selection_outcome() && *hit.last_selection_outcome() == moved.selection);
        current = moved;
    }
    assert(current.selection.selector_index == 16);
    assert(memory.apply({"research-hover-handoff-press", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    DeuterosAmigaInputDeviceEonResult press;
    press.accepted = true; press.checkpoint.generation = 1; press.checkpoint.host_event_count = 4;
    press.checkpoint.last_event_code = 0x68;
    press.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    const auto clicked = advance_deuteros_amiga_research_hover_action_eon(loop_for(current), current,
        {Kind::mouse_button_down, 0, 1, 0x4000, 64, 136, false}, press, hit, stage, memory);
    if (!clicked.accepted) throw std::runtime_error("Deuteros Research hover handoff fixture: " + clicked.error);
    assert(clicked.target.target == 0x255c0 && clicked.button.host_event_count == 4);
}
