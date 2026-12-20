#pragma once

#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_time_button_initial_call(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::uint32_t at,
                        MemoryTransferElementWidth width, std::uint32_t value) {
        assert(target.apply({"initial-time-fixture-" + std::to_string(at) + "-" + std::to_string(value), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    using Width = MemoryTransferElementWidth;
    set(memory, 0x20291, Width::byte, 1);
    set(memory, 0x1ffd4, Width::word, 1);
    set(memory, 0x202bc, Width::word, 1);
    set(memory, 0x23f5e, Width::word, 2);
    set(memory, 0x2027c, Width::word, 17);
    set(memory, 0x1c397, Width::byte, 0);
    set(memory, 0x19d5a, Width::word, 0);
    DeuterosAmigaCallbackActionPlanarEonCheckpoint planar;
    planar.generation = 1; planar.host_event_count = 3; planar.eon_applied = true;
    planar.stop_before_address = 0x23f78; planar.prior_word = 2; planar.next_word = 1;
    auto damaged = memory;
    set(damaged, 0x23f78, Width::byte, *read(damaged, 0x23f78, 1) ^ 1U);
    const auto checksum = damaged.checksum();
    assert(!begin_deuteros_amiga_time_button_initial_call(planar, damaged).accepted
        && damaged.checksum() == checksum);
    auto no_pending = memory;
    set(no_pending, 0x20291, Width::byte, 0);
    assert(!begin_deuteros_amiga_time_button_initial_call(planar, no_pending).accepted);
    const auto call = begin_deuteros_amiga_time_button_initial_call(planar, memory);
    assert(call.accepted && call.stop_before_address == 0x23ca8
        && read(memory, 0x20276, 2) == 17 && read(memory, 0x2027c, 2) == 0x38
        && read(memory, 0x2027e, 2) == 0x3c && read(memory, 0x20280, 4) == 0x64);
    const auto waiting = retain_deuteros_amiga_time_button_wait(call, planar, memory);
    assert(waiting.accepted && waiting.checkpoint.stop_before_address == 0x23f96
        && waiting.checkpoint.phase == DeuterosAmigaActionButtonPhase::waiting_release);
    auto released_memory = memory;
    set(released_memory, 0x1ffd4, Width::word, 0);
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    const auto released = advance_deuteros_amiga_action_button_wait(
        waiting.checkpoint, 4, graphics, released_memory);
    assert(released.accepted && released.checkpoint.phase == DeuterosAmigaActionButtonPhase::waiting_press);
    auto active_memory = memory;
    set(active_memory, 0x19d5a, Width::word, 2);
    set(active_memory, 0x19d64, Width::word, 3);
    const auto active = advance_deuteros_active_training_queue(call, active_memory);
    assert(active.accepted && active.stop_before_address == 0x22f28
        && read(active_memory, 0x19d64, 2) == 2);
    auto delivered_memory = memory;
    const auto delivery = advance_deuteros_amiga_initial_time_turn_delivery(call, delivered_memory);
    assert(delivery.accepted && delivery.stop_before_address == 0x23cda);
    const auto queue = advance_deuteros_idle_first_training_queue(call, memory);
    assert(queue.accepted && queue.stop_before_address == 0x22f28);
}
} // namespace eon::test
