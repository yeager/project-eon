#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_command_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_record_command(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    constexpr auto record = 0x13810U + 18U * 0xf6U;
    constexpr auto entry = 0x1a376U + 18U * 0x18U;
    set(memory, "command-queue", 0x1be90 + 43, Width::byte, 0);
    set(memory, "command-map", 0x1965a + 43, Width::byte, 19);
    set(memory, "command-gate", 0x1c372, Width::byte, 0);
    set(memory, "command-bit", 0x1970c + 43 / 8, Width::byte, 0);
    set(memory, "command-size0", 0x1c3b8, Width::byte, 42);
    set(memory, "command-size1", 0x1c3b9, Width::byte, 4);
    set(memory, "command-base", 0x19648, Width::word, 16);
    set(memory, "command-category", record + 0xef, Width::byte, 12);
    set(memory, "command-flag", entry + 3, Width::byte, 0);
    set(memory, "command-mode", record + 0x80, Width::byte, 0);
    set(memory, "command-first", record, Width::word, 0);
    for (unsigned i = 0; i < 4; ++i)
        set(memory, "command-word-" + std::to_string(i), record + 0x84 + 2 * i, Width::word, 0);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    auto clear = memory;
    const auto done = advance_deuteros_turn_post_queue_record_command(queue, clear);
    assert(done.accepted && done.stop_before_address == 0x3617e);
    assert(read(clear, 0x39396, 2) == 7 && read(clear, 0x3939a, 2) == 12 && read(clear, 0x3939c, 2) == 0);
    assert(read(clear, 0x1965a + 43, 1) == 0 && read(clear, record + 0xee, 1) == 0);
    auto active = memory;
    set(active, "command-active", record + 0x84, Width::word, 1);
    const auto boundary = advance_deuteros_turn_post_queue_record_command(queue, active);
    assert(boundary.accepted && boundary.stop_before_address == 0x36140 && read(active, 0x1965a + 43, 1) == 19);
    auto damaged = memory;
    set(damaged, "command-damaged", 0x36162, Width::byte, *read(damaged, 0x36162, 1) ^ 1U);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_turn_post_queue_record_command(queue, damaged).accepted && damaged.revision() == revision);
}
} // namespace eon::test
