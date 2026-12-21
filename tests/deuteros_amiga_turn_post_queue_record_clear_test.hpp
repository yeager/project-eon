#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_clear_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_record_clear(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    constexpr auto record = 0x13810U + 18U * 0xf6U;
    constexpr auto entry = 0x1a376U + 18U * 0x18U;
    set(memory, "clear-queue", 0x1be90 + 43, Width::byte, 0);
    set(memory, "clear-map", 0x1965a + 43, Width::byte, 19);
    set(memory, "clear-gate", 0x1c372, Width::byte, 0);
    set(memory, "clear-bit", 0x1970c + 43 / 8, Width::byte, 0);
    set(memory, "clear-size0", 0x1c3b8, Width::byte, 42);
    set(memory, "clear-size1", 0x1c3b9, Width::byte, 4);
    set(memory, "clear-base", 0x19648, Width::word, 16);
    set(memory, "clear-category", record + 0xef, Width::byte, 1);
    set(memory, "clear-flag", entry + 3, Width::byte, 0);
    set(memory, "clear-mode", record + 0x80, Width::byte, 0);
    set(memory, "clear-first", record, Width::word, 0x8001);
    for (unsigned i = 0; i < 4; ++i)
        set(memory, "clear-word-" + std::to_string(i), record + 0x84 + 2 * i, Width::word, 0);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    auto clear = memory;
    const auto done = advance_deuteros_turn_post_queue_record_clear(queue, clear);
    assert(done.accepted && done.stop_before_address == 0x36162);
    assert(read(clear, 0x1965a + 43, 1) == 0 && read(clear, record + 0xee, 1) == 0);
    auto active = memory;
    set(active, "clear-active", record + 0x88, Width::word, 1);
    const auto service = advance_deuteros_turn_post_queue_record_clear(queue, active);
    assert(service.accepted && service.stop_before_address == 0x36140 && read(active, 0x1965a + 43, 1) == 19);
    auto positive = memory;
    set(positive, "clear-positive", record, Width::word, 1);
    const auto other = advance_deuteros_turn_post_queue_record_clear(queue, positive);
    assert(other.accepted && other.stop_before_address == 0x36150);
    auto damaged = memory;
    set(damaged, "clear-damaged", 0x36130, Width::byte, *read(damaged, 0x36130, 1) ^ 1U);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_turn_post_queue_record_clear(queue, damaged).accepted && damaged.revision() == revision);
}
} // namespace eon::test
