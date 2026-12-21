#pragma once

#include "engine/deuteros_amiga_third_training_queue_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_third_training_queue(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "third-pause", 0x20291, Width::byte, 1);
    set(memory, "third-clock", 0x20278, Width::longword, 4);
    set(memory, "third-input", 0x1ffd4, Width::word, 1);
    set(memory, "third-countdown", 0x1c397, Width::byte, 0);
    set(memory, "third-first-count", 0x19d5a, Width::word, 0);
    set(memory, "third-second-count", 0x19d5c, Width::word, 0);
    set(memory, "third-count", 0x19d5e, Width::word, 0);
    set(memory, "third-timer", 0x19d68, Width::word, 12);
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2; clock.counter_after = 4;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 1;
    button.stop_before_address = 0x23f96;
    const auto first = advance_deuteros_idle_first_training_queue(clock, button, memory);
    if (!first.accepted) throw std::runtime_error(first.error);
    const auto second = advance_deuteros_second_training_queue(first, memory);
    if (!second.accepted) throw std::runtime_error(second.error);
    auto waiting = memory;
    set(waiting, "third-wait-count", 0x19d5e, Width::word, 5);
    set(waiting, "third-wait-timer", 0x19d68, Width::word, 3);
    const auto wait = advance_deuteros_third_training_queue(second, waiting);
    if (!wait.accepted) throw std::runtime_error(wait.error);
    assert(wait.status == 2 && wait.remaining == 5 && read(waiting, 0x19d68, 2) == 2);
    auto fresh = memory;
    set(fresh, "third-fresh-count", 0x19d5e, Width::word, 5);
    set(fresh, "third-fresh-timer", 0x19d68, Width::word, 0);
    const auto start = advance_deuteros_third_training_queue(second, fresh);
    assert(start.accepted && start.status == 1 && read(fresh, 0x19d68, 2) == 23);
    auto expiry = memory;
    set(expiry, "third-expiry-count", 0x19d5e, Width::word, 5);
    set(expiry, "third-expiry-timer", 0x19d68, Width::word, 1);
    for (unsigned i = 0; i < 4; ++i) set(expiry, "third-empty-slot-" + std::to_string(i), 0x19e0a + 2 * i, Width::word, 0);
    set(expiry, "third-bitmap", 0x137f7, Width::byte, 0);
    set(expiry, "third-name-counter", 0x1380e, Width::word, 0);
    set(expiry, "third-aggregate", 0x1378e, Width::longword, 123456);
    set(expiry, "third-sprite-tail", 0x1c339, Width::byte, 0x7d);
    auto distributed = expiry;
    set(distributed, "third-existing-slot", 0x19e0a, Width::word, 2);
    set(distributed, "third-existing-record", 0x197ca, Width::byte, 1);
    set(distributed, "third-existing-progress", 0x197cc, Width::byte, 38);
    const auto existing = advance_deuteros_third_training_queue(second, distributed);
    if (!existing.accepted) throw std::runtime_error(existing.error);
    assert(existing.status == 3 && existing.remaining == 0 && read(distributed, 0x197cc, 1) == 40
        && read(distributed, 0x19e0c, 2) == 1 && read(distributed, 0x197c4, 1) == 2);
    const auto created = advance_deuteros_third_training_queue(second, expiry);
    if (!created.accepted) throw std::runtime_error(created.error);
    assert(created.status == 3 && read(expiry, 0x19e0a, 2) == 1
        && read(expiry, 0x197c2, 1) == 1 && read(expiry, 0x197c4, 1) == 4
        && read(expiry, 0x19d68, 2) == 0 && read(expiry, 0x3939e, 1) == 1
        && read(expiry, 0x1c331, 1) == 0x7d && read(expiry, 0x1c332, 2) == 1
        && read(expiry, 0x1c334, 2) == 234);
    auto corrupt = memory;
    set(corrupt, "third-corrupt", 0x22fc0, Width::byte, *read(corrupt, 0x22fc0, 1) ^ 1U);
    const auto corrupt_revision = corrupt.revision();
    assert(!advance_deuteros_third_training_queue(second, corrupt).accepted && corrupt.revision() == corrupt_revision);
    const auto idle = advance_deuteros_third_training_queue(second, memory);
    if (!idle.accepted) throw std::runtime_error(idle.error);
    assert(idle.stop_before_address == 0x230ce && idle.status == 0
        && read(memory, 0x19d68, 2) == 0 && read(memory, 0x2e434, 1) == 0);
}
} // namespace eon::test
