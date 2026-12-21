#pragma once

#include "engine/deuteros_amiga_turn_post_queue_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "post-return-queue", 0x1be91, Width::byte, 0);
    set(memory, "post-return-flag", 0x1c372, Width::byte, 0);
    set(memory, "post-return-bits", 0x1970c, Width::byte, 3);
    set(memory, "post-return-map", 0x1965b, Width::byte, 0);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 1; queue.stop_before_address = 0x35e78;
    auto active = memory;
    set(active, "post-return-active-map", 0x1965b, Width::byte, 1);
    const auto boundary = advance_deuteros_turn_post_queue_return(queue, active);
    assert(boundary.accepted && boundary.stop_before_address == 0x36044 && read(active, 0x1970c, 1) == 1);
    auto gated = memory;
    set(gated, "post-return-gated", 0x1c372, Width::byte, 1);
    const auto gate = advance_deuteros_turn_post_queue_return(queue, gated);
    assert(gate.accepted && gate.stop_before_address == 0x3a038 && read(gated, 0x1970c, 1) == 3);
    const auto returned = advance_deuteros_turn_post_queue_return(queue, memory);
    assert(returned.accepted && returned.stop_before_address == 0x35e7e && read(memory, 0x1970c, 1) == 1);
    auto damaged = memory;
    set(damaged, "post-return-corrupt", 0x3642e, Width::byte, *read(damaged, 0x3642e, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_queue_return(queue, damaged).accepted);
}
} // namespace eon::test
