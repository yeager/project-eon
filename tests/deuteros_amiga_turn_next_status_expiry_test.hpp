#pragma once

#include "engine/deuteros_amiga_turn_next_status_expiry_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_next_status_expiry(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "expiry-kind", 0x1a379, Width::byte, 1);
    set(memory, "expiry-value", 0x1a37c, Width::byte, 0);
    set(memory, "expiry-flags7", 0x1a37d, Width::byte, 0xff);
    set(memory, "expiry-flags15", 0x1a385, Width::byte, 0x84);
    set(memory, "expiry-timer", 0x1a37e, Width::word, 3);
    DeuterosTurnNextStatusTimerEon timer;
    timer.accepted = true; timer.index = 0; timer.timer = 3; timer.stop_before_address = 0x238aa;
    auto zero = memory;
    const auto result = advance_deuteros_turn_next_status_expiry(timer, memory);
    assert(result.accepted && result.timer == 6 && result.stop_before_address == 0x238d6);
    assert(read(memory, 0x1a37d, 1) == 0xbf && read(memory, 0x1a385, 1) == 0x82
        && read(memory, 0x1a37e, 2) == 6);
    const auto revision = memory.revision();
    assert(!advance_deuteros_turn_next_status_expiry(timer, memory).accepted && memory.revision() == revision);
    set(zero, "expiry-zero-timer", 0x1a37e, Width::word, 0);
    timer.timer = 0;
    assert(advance_deuteros_turn_next_status_expiry(timer, zero).stop_before_address == 0x238ca);
    auto corrupt = original;
    set(corrupt, "expiry-corrupt-code", 0x238aa, Width::byte, *read(corrupt, 0x238aa, 1) ^ 1U);
    assert(!advance_deuteros_turn_next_status_expiry(timer, corrupt).accepted);
}
} // namespace eon::test
