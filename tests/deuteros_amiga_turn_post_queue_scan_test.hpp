#pragma once

#include "engine/deuteros_amiga_turn_post_queue_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    NativeRuntimeEffectBatch empty{"post-queue-empty", true, {}};
    for (unsigned i = 0; i < 160; ++i)
        empty.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be90U + i},
            Width::byte, NativeRuntimeByteOrder::big_endian, 0});
    assert(memory.apply(empty).accepted);
    set(memory, "post-queue-marker", 0x1be90, Width::byte, 0x85);
    set(memory, "post-queue-item", 0x1be91, Width::byte, 2);
    set(memory, "post-queue-ship", 0x1965b, Width::byte, 1);
    set(memory, "post-queue-type", 0x138fe, Width::byte, 7);
    DeuterosTurnPostFinalStatusEon previous;
    previous.accepted = true; previous.stop_before_address = 0x35e02;
    auto active = memory;
    set(active, "post-queue-active-type", 0x138fe, Width::byte, 8);
    set(active, "post-queue-selected", 0x19d48, Width::byte, 1);
    set(active, "post-queue-mode", 0x1be86, Width::byte, 2);
    const auto service = advance_deuteros_turn_post_queue_scan(previous, active);
    assert(service.accepted && service.index == 1 && service.stop_before_address == 0x35e72
        && read(active, 0x1be90, 1) == 5 && read(active, 0x1be91, 1) == 0);
    const auto skipped = advance_deuteros_turn_post_queue_scan(previous, memory);
    assert(skipped.accepted && skipped.index == 160 && skipped.stop_before_address == 0x23d2e
        && read(memory, 0x1be90, 1) == 5 && read(memory, 0x1be91, 1) == 2);
    auto bad = original;
    set(bad, "post-queue-corrupt", 0x35e02, Width::byte, *read(bad, 0x35e02, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_queue_scan(previous, bad).accepted);
}
} // namespace eon::test
