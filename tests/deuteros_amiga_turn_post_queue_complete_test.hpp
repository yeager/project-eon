#pragma once

#include "engine/deuteros_amiga_turn_post_queue_complete_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_complete(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "complete-mode", 0x1c370, 4);
    set(memory, "complete-gate", 0x1c372, 0);
    set(memory, "complete-first", 0x1c2d6, 0);
    set(memory, "complete-second", 0x1c2d0, 0);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 160; queue.stop_before_address = 0x23d2e;
    assert(advance_deuteros_turn_post_queue_complete(queue, memory).stop_before_address == 0x23d40);
    set(memory, "complete-high-mode", 0x1c370, 5);
    assert(advance_deuteros_turn_post_queue_complete(queue, memory).stop_before_address == 0x23d7e);
    set(memory, "complete-second-active", 0x1c2d0, 1);
    assert(advance_deuteros_turn_post_queue_complete(queue, memory).stop_before_address == 0x23d74);
    set(memory, "complete-first-active", 0x1c2d6, 1);
    assert(advance_deuteros_turn_post_queue_complete(queue, memory).stop_before_address == 0x23d62);
    set(memory, "complete-low-mode", 0x1c370, 4);
    set(memory, "complete-active-gate", 0x1c372, 1);
    assert(advance_deuteros_turn_post_queue_complete(queue, memory).stop_before_address == 0x23d62);
    auto damaged = memory;
    set(damaged, "complete-damaged", 0x23d2e, *read(damaged, 0x23d2e, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_queue_complete(queue, damaged).accepted);
    queue.index = 159;
    assert(!advance_deuteros_turn_post_queue_complete(queue, memory).accepted);
}
} // namespace eon::test
