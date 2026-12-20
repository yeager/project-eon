#pragma once

#include "engine/deuteros_amiga_turn_records_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_records(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "records-pause", 0x20291, Width::byte, 1);
    set(memory, "records-clock", 0x20278, Width::longword, 4);
    set(memory, "records-input", 0x1ffd4, Width::word, 1);
    set(memory, "records-countdown", 0x1c397, Width::byte, 0);
    set(memory, "records-first", 0x19d5a, Width::word, 0);
    set(memory, "records-second", 0x19d5c, Width::word, 0);
    set(memory, "records-third", 0x19d5e, Width::word, 0);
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
    const auto third = advance_deuteros_third_training_queue(second, memory);
    if (!third.accepted) throw std::runtime_error(third.error);
    for (unsigned i = 0; i < 16; ++i) {
        set(memory, "records-timer-" + std::to_string(i), 0x19d70 + 2 * i, Width::word, 0);
        set(memory, "records-param-" + std::to_string(i), 0x1c398 + 2 * i, Width::word, 0);
    }
    set(memory, "records-factor", 0x19d6d, Width::byte, 1);
    set(memory, "records-mask", 0x19d6e, Width::word, 3);
    set(memory, "records-param-first", 0x1c398, Width::word, 0x0203);
    set(memory, "records-param-second", 0x1c39a, Width::word, 0x0102);
    set(memory, "records-high-timer", 0x19d72, Width::word, 0x8005);
    set(memory, "records-ship", 0x1965a, Width::byte, 1);
    set(memory, "records-ship-type", 0x138fe, Width::byte, 8);
    set(memory, "records-ship-flags", 0x13846, Width::byte, 0x40);
    set(memory, "records-seed", 0x1f42a, Width::word, 0);
    set(memory, "records-table", 0x20aa6, Width::word, 5);
    set(memory, "records-random-clock", 0x20284, Width::longword, 0);
    set(memory, "records-destination", 0x13848, Width::word, 10);
    set(memory, "records-second-destination", 0x1384a, Width::word, 20);
    set(memory, "records-fraction-a", 0x19d81, Width::byte, 128);
    set(memory, "records-fraction-b", 0x19d83, Width::byte, 128);
    const auto fraction = advance_deuteros_turn_fraction(third, memory);
    if (!fraction.accepted) throw std::runtime_error(fraction.error);
    assert(fraction.carry_flags == 3);
    auto corrupt = memory;
    set(corrupt, "records-corrupt", 0x1f42c, Width::byte, *read(corrupt, 0x1f42c, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_turn_records(fraction, corrupt).accepted && corrupt.revision() == revision);
    const auto records = advance_deuteros_turn_records(fraction, memory);
    if (!records.accepted) throw std::runtime_error(records.error);
    assert(records.records_processed == 16 && records.stop_before_address == 0x231e0
        && read(memory, 0x19d70, 2) == 0x803d && read(memory, 0x13848, 2) == 12
        && read(memory, 0x19d72, 2) == 0x8004 && read(memory, 0x1384a, 2) == 21
        && read(memory, 0x1f42a, 2) == 5);
}
} // namespace eon::test
