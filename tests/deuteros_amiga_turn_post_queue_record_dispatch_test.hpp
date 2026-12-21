#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_dispatch_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_record_dispatch(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    constexpr auto record = 0x13810U + 18U * 0xf6U;
    constexpr auto entry = 0x1a376U + 18U * 0x18U;
    set(memory, "dispatch-queue", 0x1be90 + 43, Width::byte, 0);
    set(memory, "dispatch-map", 0x1965a + 43, Width::byte, 19);
    set(memory, "dispatch-gate", 0x1c372, Width::byte, 0);
    set(memory, "dispatch-bit", 0x1970c + 43 / 8, Width::byte, 0);
    set(memory, "dispatch-size0", 0x1c3b8, Width::byte, 42);
    set(memory, "dispatch-size1", 0x1c3b9, Width::byte, 4);
    set(memory, "dispatch-base", 0x19648, Width::word, 16);
    set(memory, "dispatch-category", record + 0xef, Width::byte, 1);
    set(memory, "dispatch-flag", entry + 3, Width::byte, 0);
    set(memory, "dispatch-mode", record + 0x80, Width::byte, 0);
    DeuterosTurnPostQueueScanEon queue;
    queue.accepted = true; queue.index = 43; queue.stop_before_address = 0x35e78;
    auto idle = memory;
    const auto no_mode = advance_deuteros_turn_post_queue_record_dispatch(queue, idle);
    assert(no_mode.accepted && no_mode.stop_before_address == 0x36130);
    auto called = memory;
    set(called, "dispatch-call-flag", entry + 3, Width::byte, 1);
    const auto call = advance_deuteros_turn_post_queue_record_dispatch(queue, called);
    assert(call.accepted && call.stop_before_address == 0x360f8);
    auto kind = memory;
    set(kind, "dispatch-kind-flag", entry + 3, Width::byte, 1);
    set(kind, "dispatch-kind-category", record + 0xef, Width::byte, 0);
    set(kind, "dispatch-kind", entry + 2, Width::byte, 5);
    const auto kind_call = advance_deuteros_turn_post_queue_record_dispatch(queue, kind);
    assert(kind_call.accepted && kind_call.stop_before_address == 0x360f8);
    auto mode = memory;
    set(mode, "dispatch-mode-two", record + 0x80, Width::byte, 2);
    const auto second = advance_deuteros_turn_post_queue_record_dispatch(queue, mode);
    assert(second.accepted && second.stop_before_address == 0x36126);
    auto first = memory;
    set(first, "dispatch-mode-one", record + 0x80, Width::byte, 1);
    const auto other = advance_deuteros_turn_post_queue_record_dispatch(queue, first);
    assert(other.accepted && other.stop_before_address == 0x3611e);
    auto damaged = memory;
    set(damaged, "dispatch-damaged", 0x360d0, Width::byte, *read(damaged, 0x360d0, 1) ^ 1U);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_turn_post_queue_record_dispatch(queue, damaged).accepted && damaged.revision() == revision);
}
} // namespace eon::test
