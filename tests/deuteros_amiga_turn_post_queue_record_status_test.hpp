#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_status_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_record_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "record-status-queue", 0x1be90 + 43, Width::byte, 0);
    set(memory, "record-status-map", 0x1965a + 43, Width::byte, 19);
    set(memory, "record-status-gate", 0x1c372, Width::byte, 0);
    set(memory, "record-status-bit", 0x1970c + 43 / 8, Width::byte, 0);
    set(memory, "record-status-size0", 0x1c3b8, Width::byte, 42);
    set(memory, "record-status-size1", 0x1c3b9, Width::byte, 4);
    set(memory, "record-status-base", 0x19648, Width::word, 16);
    set(memory, "record-status-category", 0x13810 + 18 * 0xf6 + 0xef, Width::byte, 39);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    const std::uint32_t inputs[] = {0, 2, 3, 4, 5, 255};
    const std::uint32_t expected[] = {0, 2, 1, 2, 1, 1};
    for (unsigned i = 0; i < 6; ++i) {
        auto branch = memory;
        set(branch, "record-status-value", 0x19722 + 39, Width::byte, inputs[i]);
        const auto result = advance_deuteros_turn_post_queue_record_status(queue, branch);
        assert(result.accepted && result.stop_before_address == 0x360d0);
        assert(read(branch, 0x19722 + 39, 1) == expected[i]);
    }
    auto invalid = memory;
    set(invalid, "record-status-invalid", 0x13810 + 18 * 0xf6 + 0xef, Width::byte, 40);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_turn_post_queue_record_status(queue, invalid).accepted && invalid.revision() == revision);
    auto damaged = memory;
    set(damaged, "record-status-damaged", 0x3609c, Width::byte, *read(damaged, 0x3609c, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_queue_record_status(queue, damaged).accepted);
}
} // namespace eon::test
