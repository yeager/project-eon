#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_display_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_record_display(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    constexpr auto record = 0x13810U + 18U * 0xf6U;
    constexpr auto entry = 0x1a376U + 18U * 0x18U;
    set(memory, "record-display-queue", 0x1be90 + 43, Width::byte, 0);
    set(memory, "record-display-map", 0x1965a + 43, Width::byte, 19);
    set(memory, "record-display-gate", 0x1c372, Width::byte, 0);
    set(memory, "record-display-bit", 0x1970c + 43 / 8, Width::byte, 0);
    set(memory, "record-display-size0", 0x1c3b8, Width::byte, 42);
    set(memory, "record-display-size1", 0x1c3b9, Width::byte, 4);
    set(memory, "record-display-base", 0x19648, Width::word, 16);
    set(memory, "record-display-category", record + 0xef, Width::byte, 12);
    set(memory, "record-display-flag", entry + 3, Width::byte, 0);
    set(memory, "record-display-mode", record + 0x80, Width::byte, 0);
    set(memory, "record-display-first", record, Width::word, 0);
    for (unsigned i = 0; i < 4; ++i)
        set(memory, "record-display-word-" + std::to_string(i), record + 0x84 + 2 * i, Width::word, 0);
    set(memory, "record-display-aggregate", 0x1378e, Width::longword, 123456);
    set(memory, "record-display-tail", 0x1c339, Width::byte, 0x7d);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    auto display = memory;
    const auto result = advance_deuteros_turn_post_queue_record_display(queue, display);
    assert(result.accepted && result.stop_before_address == 0x36186);
    assert(read(display, 0x1c331, 1) == 0x7d && read(display, 0x1c332, 2) == 7
        && read(display, 0x1c334, 2) == 234 && read(display, 0x1c336, 2) == 12
        && read(display, 0x1c338, 2) == 0 && read(display, 0x3939e, 1) == 1);
    auto damaged = memory;
    set(damaged, "record-display-damaged", 0x393a0, Width::byte, *read(damaged, 0x393a0, 1) ^ 1U);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_turn_post_queue_record_display(queue, damaged).accepted && damaged.revision() == revision);
}
} // namespace eon::test
