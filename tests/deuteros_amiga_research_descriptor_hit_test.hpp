#pragma once

#include "engine/deuteros_amiga_research_descriptor_hit_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_research_descriptor_hit(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    NativeRuntimeEffectBatch seed{"research-descriptor-fixture", true, {}};
    const auto add = [&seed](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x222b2, Width::longword, 0x21684);
    add(0x1ffc8, Width::word, 580);
    add(0x1ffce, Width::word, 42);
    add(0x3f77e, Width::word, 1);
    add(0x22292, Width::longword, 0);
    add(0x19e54 + 18 * 0x28 + 2, Width::byte, 1);
    assert(memory.apply(seed).accepted);
    const auto hit = advance_deuteros_amiga_research_descriptor_hit(memory);
    assert(hit.accepted && hit.selector_changed && !hit.original_execution_observed
        && hit.cell == 18 && hit.dispatch_index == 55 && hit.identity == 0x63
        && hit.stop_before_address == 0x22484);
    assert(read(memory, 0x222a0, 2) == 18 && read(memory, 0x2229e, 2) == 55
        && read(memory, 0x22292, 4) == 0x63 && read(memory, 0x3f77c, 2) == 1);
    const auto same = advance_deuteros_amiga_research_descriptor_hit(memory);
    assert(same.accepted && !same.selector_changed && same.stop_before_address == 0x226be);
    assert(memory.apply({"research-descriptor-outside", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8}, Width::word,
        NativeRuntimeByteOrder::big_endian, 320}}}).accepted);
    const auto checksum = memory.checksum();
    assert(!advance_deuteros_amiga_research_descriptor_hit(memory).accepted
        && memory.checksum() == checksum);
}

inline void check_deuteros_amiga_research_descriptor_motion(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    NativeRuntimeEffectBatch seed{"research-descriptor-motion-fixture", true, {}};
    const auto add = [&seed](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x222b2, Width::longword, 0x21684);
    add(0x1ffca, Width::word, 0); add(0x1ffcc, Width::word, 638);
    add(0x1ffd0, Width::word, 9); add(0x1ffd2, Width::word, 198);
    add(0x3f77e, Width::word, 1); add(0x22292, Width::longword, 0);
    add(0x19e54 + 18 * 0x28 + 2, Width::byte, 1);
    assert(memory.apply(seed).accepted);
    DeuterosAmigaInputDeviceEonHostEvent event;
    event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion;
    event.mouse_x = 282; event.mouse_y = 36;
    DeuterosAmigaInputDeviceEonResult input;
    input.accepted = true; input.checkpoint.generation = 1; input.checkpoint.host_event_count = 2;
    input.checkpoint.last_event_code = 0xff;
    input.checkpoint.last_mouse_x = event.mouse_x; input.checkpoint.last_mouse_y = event.mouse_y;
    auto incorrect_bounds = memory;
    assert(incorrect_bounds.apply({"research-descriptor-motion-wrong-bounds", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffcc}, Width::word,
        NativeRuntimeByteOrder::big_endian, 640}}}).accepted);
    const auto rejected_revision = incorrect_bounds.revision();
    assert(!advance_deuteros_amiga_research_descriptor_motion(event, input, incorrect_bounds).accepted
        && incorrect_bounds.revision() == rejected_revision);
    const auto motion = advance_deuteros_amiga_research_descriptor_motion(event, input, memory);
    assert(motion.accepted && motion.native_x == 580 && motion.native_y == 42
        && motion.hit.cell == 18 && motion.hit.identity == 0x63 && motion.hit.dispatch_index == 55);
    assert(memory.apply({"research-descriptor-release-word", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, Width::word,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    DeuterosAmigaResearchInputWaitEon gate{true, false, {}, 1, 2, 3, 0x223f0, 0};
    DeuterosAmigaInputDeviceEonHostEvent release;
    release.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up;
    release.mouse_button = 1;
    DeuterosAmigaInputDeviceEonResult released;
    released.accepted = true; released.checkpoint.generation = 1;
    released.checkpoint.host_event_count = 3; released.checkpoint.last_event_code = 0xe8;
    released.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    auto invalid_release = released; invalid_release.checkpoint.generation = 2;
    const auto release_checksum = memory.checksum();
    assert(!advance_deuteros_research_descriptor_released_motion(gate, release, invalid_release, memory).accepted
        && memory.checksum() == release_checksum);
    const auto stationary = advance_deuteros_research_descriptor_released_motion(gate, release, released, memory);
    assert(stationary.accepted && stationary.hit.cell == 18 && !stationary.hit.selector_changed
        && stationary.viewport_x == 282 && stationary.viewport_y == 36);
    const auto checksum = memory.checksum();
    ++event.mouse_x;
    assert(!advance_deuteros_amiga_research_descriptor_motion(event, input, memory).accepted
        && memory.checksum() == checksum);
}
} // namespace eon::test
