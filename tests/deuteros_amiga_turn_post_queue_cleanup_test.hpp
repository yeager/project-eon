#pragma once

#include "engine/deuteros_amiga_turn_post_queue_cleanup_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_cleanup(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "cleanup-queue", 0x1be90 + 43, Width::byte, 0);
    set(memory, "cleanup-map", 0x1965a + 43, Width::byte, 19);
    set(memory, "cleanup-gate", 0x1c372, Width::byte, 0);
    set(memory, "cleanup-bit", 0x1970c + 43 / 8, Width::byte, 0);
    set(memory, "cleanup-size0", 0x1c3b8, Width::byte, 42);
    set(memory, "cleanup-size1", 0x1c3b9, Width::byte, 4);
    set(memory, "cleanup-count", 0x196fa + 9 + 1, Width::byte, 3);
    set(memory, "cleanup-base", 0x19648, Width::word, 16);
    set(memory, "cleanup-word", 0x13026, Width::word, 0xffff);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    auto unmarked = memory;
    const auto clear = advance_deuteros_turn_post_queue_cleanup(queue, unmarked);
    assert(clear.accepted && clear.stop_before_address == 0x3609c);
    assert(read(unmarked, 0x13026, 2) == 0xfffb && read(unmarked, 0x19704, 1) == 2);
    auto marked = memory;
    set(marked, "cleanup-marked", 0x1970c + 43 / 8, Width::byte, 1U << (43 & 7));
    set(marked, "cleanup-marked-count", 0x196fb, Width::byte, 2);
    const auto kept = advance_deuteros_turn_post_queue_cleanup(queue, marked);
    assert(kept.accepted && kept.stop_before_address == 0x3609c && read(marked, 0x13026, 2) == 0xffff);
    auto service = memory;
    set(service, "cleanup-service-bit", 0x1970c + 43 / 8, Width::byte, 1U << (43 & 7));
    set(service, "cleanup-service-count", 0x196fb, Width::byte, 1);
    const auto boundary = advance_deuteros_turn_post_queue_cleanup(queue, service);
    assert(boundary.accepted && boundary.stop_before_address == 0x36072 && read(service, 0x13026, 2) == 0xffff);
    auto damaged = memory;
    set(damaged, "cleanup-damaged", 0x36078, Width::byte, *read(damaged, 0x36078, 1) ^ 1U);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_turn_post_queue_cleanup(queue, damaged).accepted && damaged.revision() == revision);
}
} // namespace eon::test
