#pragma once

#include "engine/deuteros_amiga_turn_next_status_empty_dispatch_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_next_status_empty_dispatch(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "empty-dispatch-kind", 0x1a379, Width::byte, 1);
    set(memory, "empty-dispatch-value", 0x1a37c, Width::byte, 0);
    set(memory, "empty-dispatch-timer", 0x1a37e, Width::word, 0);
    set(memory, "empty-dispatch-selector", 0x1a384, Width::byte, 0x81);
    DeuterosTurnNextStatusExpiryEon expiry;
    expiry.accepted = true; expiry.index = 0; expiry.timer = 0; expiry.stop_before_address = 0x238ca;
    const auto revision = memory.revision();
    const auto result = advance_deuteros_turn_next_status_empty_dispatch(expiry, memory);
    assert(result.accepted && result.dispatch_index == 1 && result.stop_before_address == 0x238d6
        && memory.revision() == revision);
    set(memory, "empty-dispatch-other", 0x1a384, Width::byte, 0);
    assert(!advance_deuteros_turn_next_status_empty_dispatch(expiry, memory).accepted);
    set(memory, "empty-dispatch-selector-again", 0x1a384, Width::byte, 1);
    set(memory, "empty-dispatch-corrupt-entry", 0x237df, Width::byte, 0);
    assert(!advance_deuteros_turn_next_status_empty_dispatch(expiry, memory).accepted);
}
} // namespace eon::test
