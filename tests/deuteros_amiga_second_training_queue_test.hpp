#pragma once

#include "engine/deuteros_amiga_second_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_second_training_queue(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "second-pause", 0x20291, Width::byte, 1);
    set(memory, "second-clock", 0x20278, Width::longword, 4);
    set(memory, "second-input", 0x1ffd4, Width::word, 1);
    set(memory, "second-countdown", 0x1c397, Width::byte, 0);
    set(memory, "first-count", 0x19d5a, Width::word, 1);
    set(memory, "first-timer", 0x19d64, Width::word, 3);
    set(memory, "second-count", 0x19d5c, Width::word, 2);
    set(memory, "second-timer", 0x19d66, Width::word, 1);
    set(memory, "second-team", 0x19dc6, Width::word, 0);
    set(memory, "second-names", 0x1380e, Width::word, 0);
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2; clock.counter_after = 4;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 1;
    button.stop_before_address = 0x23f96;
    const auto first = advance_deuteros_active_training_queue(clock, button, memory);
    if (!first.accepted) throw std::runtime_error(first.error);
    assert(first.stop_before_address == 0x22f28);
    auto waiting = memory;
    set(waiting, "second-wait", 0x19d66, Width::word, 3);
    const auto wait = advance_deuteros_second_training_queue(first, waiting);
    if (!wait.accepted) throw std::runtime_error(wait.error);
    assert(wait.status == 2 && wait.remaining == 2 && read(waiting, 0x19d66, 2) == 2);
    auto existing = memory;
    set(existing, "second-existing-team", 0x19dc6, Width::word, 7);
    set(existing, "second-existing-name", 0x197f3, Width::byte, 1);
    set(existing, "second-existing-progress", 0x197f4, Width::byte, 200);
    auto invalid = memory;
    set(invalid, "second-corrupt", 0x22f28, Width::byte, *read(invalid, 0x22f28, 1) ^ 1U);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_second_training_queue(first, invalid).accepted && invalid.revision() == revision);
    const auto second = advance_deuteros_second_training_queue(first, memory);
    if (!second.accepted) throw std::runtime_error(second.error);
    assert(second.stop_before_address == 0x22fc0 && second.status == 3 && second.team == 1
        && read(memory, 0x19dc6, 2) == 1 && read(memory, 0x197c2, 1) == 0x41
        && read(memory, 0x197c3, 1) == 1 && read(memory, 0x197c4, 1) == 1
        && read(memory, 0x197c5, 1) == read(original, 0x22df2, 1)
        && read(memory, 0x19d5c, 2) == 0 && read(memory, 0x19d66, 2) == 0);
    const auto overflow = advance_deuteros_second_training_queue(first, existing);
    if (!overflow.accepted) throw std::runtime_error(overflow.error);
    assert(overflow.status == 2 && overflow.remaining == 2 && read(existing, 0x197f4, 1) == 200
        && read(existing, 0x19d66, 2) == 4);
}
} // namespace eon::test
