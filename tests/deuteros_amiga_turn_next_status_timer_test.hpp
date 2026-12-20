#pragma once

#include "engine/deuteros_amiga_turn_next_status_timer_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_next_status_timer(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "next-timer-counter", 0x1bf30, Width::byte, 1);
    set(memory, "next-timer-kind", 0x1a379, Width::byte, 1);
    set(memory, "next-timer-category", 0x1a378, Width::byte, 0);
    set(memory, "next-timer-mask", 0x3680c, Width::byte, 0);
    set(memory, "next-timer-value", 0x1a37c, Width::byte, 2);
    set(memory, "next-timer-count", 0x1a37e, Width::word, 2);
    DeuterosTurnNextStatusScanEon scan;
    scan.accepted = scan.record_found = true; scan.index = 0;
    scan.record_address = 0x1a376; scan.counter = 1; scan.stop_before_address = 0x23880;
    auto expiry = memory;
    set(expiry, "next-timer-expiry-value", 0x1a37c, Width::byte, 1);
    const auto expired = advance_deuteros_turn_next_status_timer(scan, expiry);
    assert(expired.accepted && expired.stop_before_address == 0x238aa && read(expiry, 0x1a37c, 1) == 0);
    const auto tick = advance_deuteros_turn_next_status_timer(scan, memory);
    assert(tick.accepted && tick.timer == 1 && tick.stop_before_address == 0x238d6
        && read(memory, 0x1a37c, 1) == 1);
    auto last = expiry;
    set(last, "next-timer-last-count", 0x1a37e, Width::word, 1);
    set(last, "next-timer-last-mask", 0x3680c, Width::byte, 1);
    assert(advance_deuteros_turn_next_status_timer(scan, last).stop_before_address == 0x238ca);
    auto corrupt = memory;
    set(corrupt, "next-timer-corrupt", 0x23880, Width::byte, *read(corrupt, 0x23880, 1) ^ 1U);
    assert(!advance_deuteros_turn_next_status_timer(scan, corrupt).accepted);
}
} // namespace eon::test
