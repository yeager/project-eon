#pragma once

#include "engine/deuteros_amiga_turn_post_status_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "post-counter", 0x1bf30, Width::byte, 1);
    set(memory, "post-kind", 0x1aca9, Width::byte, 1);
    set(memory, "post-category", 0x1aca8, Width::byte, 0);
    set(memory, "post-mask", 0x3680c, Width::byte, 0);
    set(memory, "post-value", 0x1acac, Width::byte, 2);
    set(memory, "post-timer", 0x1acae, Width::word, 4);
    DeuterosTurnSecondaryStatusScanEon scan;
    scan.accepted = scan.record_found = true; scan.record_address = 0x1aca6;
    scan.counter = 1; scan.stop_before_address = 0x238f6;
    auto expiry = memory;
    set(expiry, "post-expire", 0x1acac, Width::byte, 1);
    set(expiry, "post-flags7", 0x1acad, Width::byte, 0x40);
    set(expiry, "post-flags15", 0x1acb5, Width::byte, 4);
    const auto shifted = advance_deuteros_turn_secondary_status_timer(scan, expiry);
    assert(shifted.accepted && shifted.stop_before_address == 0x23986
        && read(expiry, 0x1acae, 2) == 7 && read(expiry, 0x1acad, 1) == 0
        && read(expiry, 0x1acb5, 1) == 2);
    const auto timer = advance_deuteros_turn_secondary_status_timer(scan, memory);
    assert(timer.accepted && timer.stop_before_address == 0x23986
        && read(memory, 0x1acac, 1) == 1 && read(memory, 0x1acae, 2) == 3);
    const auto resumed = resume_deuteros_turn_secondary_status_scan(timer, scan, memory);
    assert(resumed.accepted && !resumed.record_found && resumed.stop_before_address == 0x23990);
    for (unsigned i = 0; i < 16; ++i)
        set(memory, "post-final-empty-" + std::to_string(i), 0x1bc69U + i * 0x22U, Width::byte, 0);
    const auto empty = advance_deuteros_turn_final_status_scan(resumed, memory);
    assert(empty.accepted && !empty.record_found && empty.index == 16 && empty.stop_before_address == 0x23af6);
    set(memory, "post-final-last", 0x1bc69U + 15U * 0x22U, Width::byte, 1);
    const auto found = advance_deuteros_turn_final_status_scan(resumed, memory);
    assert(found.accepted && found.record_found && found.index == 15 && found.stop_before_address == 0x239a4);
    auto damaged = memory;
    set(damaged, "post-damaged", 0x23990, Width::byte, *read(damaged, 0x23990, 1) ^ 1U);
    assert(!advance_deuteros_turn_final_status_scan(resumed, damaged).accepted);
}
} // namespace eon::test
