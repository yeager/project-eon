#pragma once

#include "engine/deuteros_amiga_turn_post_queue_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_resume(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "resume-current", 0x1be90 + 43, Width::byte, 0);
    set(memory, "resume-map-current", 0x1965a + 43, Width::byte, 0);
    set(memory, "resume-earlier", 0x1be90, Width::byte, 0x83);
    set(memory, "resume-marked", 0x1be90 + 44, Width::byte, 0x83);
    set(memory, "resume-next", 0x1be90 + 45, Width::byte, 4);
    set(memory, "resume-map-next", 0x1965a + 45, Width::byte, 19);
    set(memory, "resume-type", 0x13810 + 18 * 0xf6 + 0xee, Width::byte, 8);
    set(memory, "resume-selection", 0x19d48, Width::byte, 45);
    set(memory, "resume-mode", 0x1be86, Width::byte, 1);
    DeuterosTurnPostQueueRecordDisplayEon display;
    display.accepted = true; display.index = 43; display.stop_before_address = 0x36186;
    auto next = memory;
    const auto resumed = resume_deuteros_turn_post_queue_scan(display, next);
    assert(resumed.accepted && resumed.index == 45 && resumed.stop_before_address == 0x35e72);
    assert(read(next, 0x1be90, 1) == 0x83 && read(next, 0x1be90 + 44, 1) == 3
        && read(next, 0x1be90 + 45, 1) == 0);
    auto ordinary = memory;
    set(ordinary, "resume-other-selection", 0x19d48, Width::byte, 0);
    const auto other = resume_deuteros_turn_post_queue_scan(display, ordinary);
    assert(other.accepted && other.index == 45 && other.stop_before_address == 0x35e78);
    auto stale = memory;
    set(stale, "resume-stale-map", 0x1965a + 43, Width::byte, 19);
    const auto revision = stale.revision();
    assert(!resume_deuteros_turn_post_queue_scan(display, stale).accepted && stale.revision() == revision);
    auto damaged = memory;
    set(damaged, "resume-damaged", 0x36186, Width::byte, *read(damaged, 0x36186, 1) ^ 1U);
    assert(!resume_deuteros_turn_post_queue_scan(display, damaged).accepted);
}
} // namespace eon::test
