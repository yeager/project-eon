#pragma once

#include "engine/deuteros_amiga_turn_post_final_status_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_final_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    {
        auto timers = original;
        const auto write = [&](unsigned at, Width width, unsigned value) {
            assert(timers.apply({"post-timer-test-" + std::to_string(timers.revision()), true,
                {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                    NativeRuntimeByteOrder::big_endian, value}}}).accepted);
        };
        write(0x1c38f, Width::byte, 3);
        for (unsigned i = 0; i < 9; ++i) write(0x1c282 + 2 * i, Width::word, 5);
        DeuterosTurnPostFinalStatusEon caller;
        caller.accepted = true; caller.stop_before_address = 0x38cc8;
        const auto result = advance_deuteros_post_timer(caller, timers);
        assert(result.accepted && result.stop_before_address == 0x38cfe);
        assert(read(timers, 0x1c282, 2) == 4 && read(timers, 0x1c288, 2) == 5);
        write(0x1c282, Width::word, 1);
        const auto expiry = advance_deuteros_post_timer(caller, timers);
        assert(expiry.accepted && expiry.index == 0 && expiry.stop_before_address == 0x38d16);
        write(0x1c270, Width::word, 0);
        write(0x1965a, Width::byte, 0);
        auto expired = timers;
        const auto cleared = advance_deuteros_post_timer_empty_expiry(expiry, expired);
        assert(cleared.accepted && cleared.stop_before_address == 0x38e16
            && read(expired, 0x1c282, 2) == 0);
        const auto resumed = resume_deuteros_post_timer_empty_expiry(cleared, expired);
        assert(resumed.accepted && resumed.stop_before_address == 0x38cfe
            && read(expired, 0x1c282, 2) == 0 && read(expired, 0x1c284, 2) == 3);
        write(0x1965a, Width::byte, 1);
        const auto revision = timers.revision();
        assert(!advance_deuteros_post_timer_empty_expiry(expiry, timers).accepted
            && timers.revision() == revision);
        write(0x1c282, Width::word, 0x8005);
        const auto active = advance_deuteros_post_timer(caller, timers);
        assert(active.accepted && active.stop_before_address == 0x38e18);
        const auto printed = advance_deuteros_post_timer_active(active, timers);
        assert(printed.accepted && printed.stop_before_address == 0x38e20
            && read(timers, 0x1c282, 2) == 0x8004);
        write(0x1c282, Width::word, 0x8001);
        write(0x1965a, Width::byte, 0);
        const auto active_last = advance_deuteros_post_timer(caller, timers);
        const auto active_expiry = advance_deuteros_post_timer_active(active_last, timers);
        assert(active_expiry.accepted && active_expiry.stop_before_address == 0x38e4a);
        const auto active_cleared = advance_deuteros_post_timer_active_empty_expiry(active_expiry, timers);
        assert(active_cleared.accepted && active_cleared.stop_before_address == 0x38e16
            && read(timers, 0x1c282, 2) == 0);
        assert(resume_deuteros_post_timer_empty_expiry(active_cleared, timers).accepted);
    }
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    for (unsigned i = 0; i < 16; ++i)
        set(memory, "post-final-kind-" + std::to_string(i), 0x1bc69U + i * 0x22U, Width::byte, 0);
    set(memory, "post-final-first", 0x1a354, Width::word, 0);
    set(memory, "post-final-counter", 0x1bf32, Width::word, 0);
    set(memory, "post-final-pointer", 0x21130, Width::longword, 0);
    set(memory, "post-final-flag", 0x1c372, Width::byte, 0);
    set(memory, "post-final-busy", 0x38cba, Width::byte, 0);
    set(memory, "post-final-delay", 0x1c392, Width::byte, 1);
    DeuterosTurnFinalStatusScanEon scan;
    scan.accepted = true; scan.index = 16; scan.record_address = 0x1be86; scan.stop_before_address = 0x23af6;
    auto active = memory;
    set(active, "post-final-active", 0x1a354, Width::word, 15);
    set(active, "post-final-phase", 0x36848, Width::byte, 1);
    set(active, "post-final-earth-input-a", 0x19d90, Width::word, 2);
    set(active, "post-final-earth-input-b", 0x19d94, Width::word, 2);
    set(active, "post-final-earth-stock", 0x19da2, Width::word, 0);
    const auto boundary = advance_deuteros_turn_post_final_status(scan, active);
    assert(boundary.accepted && boundary.stop_before_address == 0x35e02
        && read(active, 0x36848, 1) == 2 && read(active, 0x19da2, 2) == 3
        && read(active, 0x19d90, 2) == 0 && read(active, 0x19d94, 2) == 0);
    auto damaged_production = memory;
    set(damaged_production, "post-final-damaged-production", 0x1a354, Width::word, 15);
    set(damaged_production, "post-final-damaged-production-code", 0x36858, Width::byte,
        *read(damaged_production, 0x36858, 1) ^ 1U);
    const auto revision = damaged_production.revision();
    assert(!advance_deuteros_turn_post_final_status(scan, damaged_production).accepted
        && damaged_production.revision() == revision);
    const auto continued = advance_deuteros_turn_post_final_status(scan, memory);
    assert(continued.accepted && continued.stop_before_address == 0x35e02
        && read(memory, 0x1c392, 1) == 0 && read(memory, 0x21130, 4) == 0);
    auto suffix_only = memory;
    set(suffix_only, "post-suffix-phase", 0x36848, Width::byte, 17);
    set(suffix_only, "post-suffix-timer", 0x1c282, Width::word, 5);
    const auto suffix = resume_deuteros_turn_post_timer_suffix(suffix_only);
    assert(suffix.accepted && read(suffix_only, 0x36848, 1) == 17
        && read(suffix_only, 0x1c282, 2) == 5);
    auto stale = memory;
    set(stale, "post-final-stale", 0x1bc69, Width::byte, 1);
    assert(!advance_deuteros_turn_post_final_status(scan, stale).accepted);
    auto damaged = memory;
    set(damaged, "post-final-damaged", 0x23d02, Width::byte, *read(damaged, 0x23d02, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_final_status(scan, damaged).accepted);
}
} // namespace eon::test
