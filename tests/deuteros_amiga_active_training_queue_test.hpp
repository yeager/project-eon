#pragma once

#include "engine/deuteros_amiga_active_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_active_training_queue(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "active-queue-pause", 0x20291, Width::byte, 1);
    set(memory, "active-queue-clock", 0x20278, Width::longword, 4);
    set(memory, "active-queue-input", 0x1ffd4, Width::word, 1);
    set(memory, "active-queue-countdown", 0x1c397, Width::byte, 2);
    set(memory, "active-queue-trainees", 0x19d5a, Width::word, 2);
    set(memory, "active-queue-timer", 0x19d64, Width::word, 1);
    set(memory, "active-queue-team", 0x19dfc, Width::word, 0);
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2; clock.counter_after = 4;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 1;
    button.stop_before_address = 0x23f96;
    auto invalid = memory;
    set(invalid, "active-queue-corrupt", 0x22e98, Width::byte, *read(invalid, 0x22e98, 1) ^ 1U);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_active_training_queue(clock, button, invalid).accepted && invalid.revision() == revision);
    auto waiting = memory;
    set(waiting, "active-queue-waiting", 0x19d64, Width::word, 3);
    const auto tick = advance_deuteros_active_training_queue(clock, button, waiting);
    if (!tick.accepted) throw std::runtime_error(tick.error);
    assert(tick.status == 2 && tick.remaining == 2 && tick.stop_before_address == 0x22f28
        && read(waiting, 0x19d64, 2) == 2 && read(waiting, 0x1c397, 1) == 1);
    auto started = memory;
    set(started, "active-queue-start", 0x19d64, Width::word, 0);
    const auto start = advance_deuteros_active_training_queue(clock, button, started);
    if (!start.accepted) throw std::runtime_error(start.error);
    assert(start.status == 1 && start.remaining == 23 && read(started, 0x19d64, 2) == 23);
    auto assigned = memory;
    const auto expired = advance_deuteros_active_training_queue(clock, button, memory);
    if (!expired.accepted) throw std::runtime_error(expired.error);
    assert(expired.status == 3 && expired.allocation.accepted && expired.team == 1
        && expired.stop_before_address == 0x22eca && read(memory, 0x19dfc, 2) == 1
        && read(memory, 0x137f7, 1) == 0x80 && read(memory, 0x19d64, 2) == 1);
    set(assigned, "active-queue-assigned-timer", 0x19d64, Width::word, 1);
    set(assigned, "active-queue-assigned-team", 0x19dfc, Width::word, 7);
    const auto existing = advance_deuteros_active_training_queue(clock, button, assigned);
    assert(existing.accepted && existing.team == 7 && !existing.allocation.accepted
        && read(assigned, 0x19dfc, 2) == 7);
}
} // namespace eon::test
