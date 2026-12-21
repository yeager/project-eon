#pragma once

#include "engine/deuteros_amiga_turn_post_queue_status_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            Width::byte, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "post-status-queue", 0x1be90 + 43, 0);
    set(memory, "post-status-map", 0x1965a + 43, 1);
    set(memory, "post-status-gate", 0x1c372, 0);
    set(memory, "post-status-bit", 0x1970c + 43 / 8, 1U << (43 & 7));
    set(memory, "post-status-size0", 0x1c3b8, 42);
    set(memory, "post-status-size1", 0x1c3b9, 4);
    set(memory, "post-status-count", 0x196fb, 1);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    auto marked = memory;
    const auto done = advance_deuteros_turn_post_queue_status(queue, marked);
    assert(done.accepted && done.stop_before_address == 0x36072);
    assert(read(marked, 0x196fb, 1) == 0 && read(marked, 0x1970c + 43 / 8, 1) == 0);
    auto unmarked = memory;
    set(unmarked, "post-status-unmarked", 0x1970c + 43 / 8, 0);
    set(unmarked, "post-status-other-count", 0x196fa + 9 + 1, 0);
    const auto other = advance_deuteros_turn_post_queue_status(queue, unmarked);
    assert(other.accepted && other.stop_before_address == 0x36078);
    assert(read(unmarked, 0x196fa + 9 + 1, 1) == 255);
    auto gated = memory;
    set(gated, "post-status-gated", 0x1c372, 1);
    const auto gate = advance_deuteros_turn_post_queue_status(queue, gated);
    assert(gate.accepted && gate.stop_before_address == 0x3a038);
    assert(read(gated, 0x196fb, 1) == 1);
    auto invalid = memory;
    set(invalid, "post-status-damaged", 0x36044, *read(invalid, 0x36044, 1) ^ 1U);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_turn_post_queue_status(queue, invalid).accepted && invalid.revision() == revision);
}
} // namespace eon::test
