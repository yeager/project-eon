#pragma once

#include "engine/deuteros_amiga_research_department_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_department_return(const NativeRuntimeMemory& original,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination) {
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch seed{"research-department-return-fixture", true, {}};
    const auto add = [&seed](std::uint32_t address, Width width, std::uint32_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x222b2, Width::longword, 0x21684); add(0x22292, Width::longword, 0x56);
    add(0x2229e, Width::word, 55); add(0x222a0, Width::word, 5);
    add(0x19e54 + 5 * 0x28 + 2, Width::byte, 1); add(0x1ffd4, Width::word, 0);
    add(0x222ae, Width::longword, 0x2151a); add(0x2151a, Width::longword, 0x13020);
    add(0x13020, Width::longword, 0x1301e); add(0x1301e, Width::word, 0x0bc1);
    // The owned resource service saves the previous interrupt vector inside
    // the selector span and installs its handler at $6c.
    add(0x224e6, Width::longword, 0x1fb00); add(0x6c, Width::longword, 0x224cc);
    assert(memory.apply(seed).accepted);
    assert(matches_deuteros_research_selector_source(memory));
    auto invalid_vector = memory;
    assert(invalid_vector.apply({"research-invalid-vector", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x6c}, Width::longword,
        NativeRuntimeByteOrder::big_endian, 0x1234}}}).accepted);
    assert(!matches_deuteros_research_selector_source(invalid_vector));
    auto invalid_code = memory;
    assert(invalid_code.apply({"research-invalid-selector", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x224ea}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
    assert(!matches_deuteros_research_selector_source(invalid_code));
    for (const auto address : {0x223f0U, 0x224e5U, 0x224faU, 0x225ceU, 0x2275fU}) {
        auto damaged = memory;
        const auto byte = damaged.read_linear_range(address, 1);
        assert(byte && damaged.apply({"research-selector-boundary-" + std::to_string(address), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, Width::byte,
            NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*byte)[0] ^ 1U)}}}).accepted);
        assert(!matches_deuteros_research_selector_source(damaged));
    }
    DeuterosAmigaTitleHitSelectionEonCompatibilityService hit(1);
    DeuterosAmigaInputDeviceEonHostEvent event;
    event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion;
    DeuterosAmigaInputDeviceEonResult input;
    input.accepted = true; input.checkpoint.generation = 1;
    input.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    input.checkpoint.last_event_code = 0xff;
    const auto move = [&](std::uint16_t x, std::uint16_t y, std::uint64_t count) {
        event.mouse_x = x; event.mouse_y = y;
        input.checkpoint.last_mouse_x = x; input.checkpoint.last_mouse_y = y;
        input.checkpoint.host_event_count = count;
        return advance_deuteros_research_department_return(event, input, hit, profile, stage, destination, memory);
    };
    const auto production = move(0, 82, 1);
    assert(production.accepted && production.selection.selector_identity == 13
        && production.selection.selector_index == 9 && production.native_x == 16 && production.native_y == 88);
    const auto training = move(0, 130, 2);
    assert(training.accepted && training.selection.selector_identity == 10 && training.selection.selector_index == 15
        && training.selection.sequence > production.selection.sequence);
    const auto research = move(16, 130, 3);
    assert(research.accepted && research.selection.selector_identity == 12 && research.selection.selector_index == 16
        && research.native_x == 48 && research.native_y == 136 && research.selection.sequence > training.selection.sequence);
    const auto stationary = move(16, 130, 4);
    assert(stationary.accepted && !stationary.selection.selector_changed);
    assert(memory.apply({"research-empty-grid-fixture", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22292}, Width::longword, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2229e}, Width::word, NativeRuntimeByteOrder::big_endian, 55},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222a0}, Width::word, NativeRuntimeByteOrder::big_endian, 0},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8}, Width::word, NativeRuntimeByteOrder::big_endian, 580},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce}, Width::word, NativeRuntimeByteOrder::big_endian, 42},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e54 + 18 * 0x28 + 2}, Width::byte,
            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    auto invalid_grid = memory;
    assert(invalid_grid.apply({"research-nonempty-grid-fixture", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e54 + 18 * 0x28 + 2}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    event.mouse_x = 0; event.mouse_y = 82;
    input.checkpoint.last_mouse_x = 0; input.checkpoint.last_mouse_y = 82;
    input.checkpoint.host_event_count = 5;
    const auto invalid_checksum = invalid_grid.checksum();
    assert(!advance_deuteros_research_department_return(event, input, hit, profile, stage, destination,
        invalid_grid).accepted && invalid_grid.checksum() == invalid_checksum);
    const auto from_empty = move(0, 82, 5);
    assert(from_empty.accepted && from_empty.selection.selector_identity == 13
        && from_empty.selection.sequence > stationary.selection.sequence);
    // Slot 2 is masked out. The source clears the previous department.
    const auto blank = move(0, 98, 6);
    assert(blank.accepted && blank.selection.map_slot_valid && blank.selection.selector_changed
        && blank.selection.selector_identity == 0 && blank.selection.selector_index == 0
        && deuteros_action_button_detail::read(memory, 0x22292, 4) == 0);
    // An out-of-range row leaves the old slot untouched. The next valid
    // department must still be reachable without retaining the old hover.
    const auto blank_row = move(0, 74, 7);
    assert(blank_row.accepted && !blank_row.selection.map_slot_valid
        && !blank_row.selection.selector_changed && blank_row.selection.selector_identity == 0);
    const auto after_blank = move(0, 130, 8);
    assert(after_blank.accepted && after_blank.selection.selector_identity == 10
        && after_blank.selection.selector_changed && after_blank.selection.sequence > blank_row.selection.sequence);
    input.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::stopped_before_unknown_service;
    input.callback_stop_address = 0x20118;
    const auto callback_motion = move(16, 130, 9);
    assert(callback_motion.accepted && callback_motion.selection.selector_identity == 12);
    input.callback_stop_address = 0x2011a;
    assert(!move(0, 82, 10).accepted);
    input.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    const auto checksum = memory.checksum();
    const auto sequence = hit.last_sequence();
    assert(!move(41, 130, 5).accepted && memory.checksum() == checksum && hit.last_sequence() == sequence);
    input.checkpoint.generation = 2;
    assert(!move(0, 82, 6).accepted && memory.checksum() == checksum && hit.last_sequence() == sequence);
}
} // namespace eon::test
