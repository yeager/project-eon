#pragma once

#include "engine/deuteros_amiga_turn_next_status_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_next_status_resume(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({"next-resume-fixture-" + std::to_string(at) + "-" + std::to_string(value), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, 0x1bf30, Width::byte, 7);
    set(memory, 0x1a379, Width::byte, 1);
    set(memory, 0x1a37e, Width::word, 3);
    set(memory, 0x1a391, Width::byte, 0);
    set(memory, 0x1a3a9, Width::byte, 1);
    set(memory, 0x1a3ae, Width::word, 5);
    DeuterosTurnNextStatusTimerEon timer;
    timer.accepted = true; timer.index = 0; timer.timer = 3; timer.stop_before_address = 0x238d6;
    const auto revision = memory.revision();
    const auto next = resume_deuteros_turn_next_status_scan(timer, memory);
    assert(next.accepted && next.record_found && next.index == 2 && next.counter == 7
        && next.record_address == 0x1a3a6 && memory.revision() == revision);
    timer.timer = 2;
    assert(!resume_deuteros_turn_next_status_scan(timer, memory).accepted);
    auto damaged = memory;
    set(damaged, 0x23872, Width::byte, *read(damaged, 0x23872, 1) ^ 1U);
    timer.timer = 3;
    assert(!resume_deuteros_turn_next_status_scan(timer, damaged).accepted);
    auto shifted = memory;
    set(shifted, 0x1a37e, Width::word, 6);
    DeuterosTurnNextStatusExpiryEon expiry;
    expiry.accepted = true; expiry.index = 0; expiry.timer = 6; expiry.stop_before_address = 0x238d6;
    assert(resume_deuteros_turn_next_status_scan(expiry, shifted).index == 2);
    set(memory, 0x1a37e, Width::word, 0);
    DeuterosTurnNextStatusEmptyDispatchEon dispatch;
    dispatch.accepted = true; dispatch.index = 0; dispatch.stop_before_address = 0x238d6;
    assert(resume_deuteros_turn_next_status_scan(dispatch, memory).index == 2);
    set(memory, 0x1a3ae, Width::word, 0);
    const auto end = resume_deuteros_turn_next_status_scan(dispatch, memory);
    // Other original records may be active. Restrict the fixture to the
    // final record to exercise the exact DBRA exit without changing them.
    set(memory, 0x1a376U + 97U * 0x18U + 3U, Width::byte, 1);
    set(memory, 0x1a376U + 97U * 0x18U + 8U, Width::word, 0);
    dispatch.index = 97;
    const auto last = resume_deuteros_turn_next_status_scan(dispatch, memory);
    assert(end.accepted && last.accepted && !last.record_found && last.index == 98
        && last.stop_before_address == 0x238e0 && read(memory, 0x1bf30, 1) == 7);
}
} // namespace eon::test
