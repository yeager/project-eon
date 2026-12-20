#pragma once

#include "engine/deuteros_amiga_turn_ship_scan_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_ship_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "scan-pause", 0x20291, Width::byte, 1);
    set(memory, "scan-clock", 0x20278, Width::longword, 4);
    set(memory, "scan-input", 0x1ffd4, Width::word, 1);
    set(memory, "scan-countdown", 0x1c397, Width::byte, 0);
    set(memory, "scan-first", 0x19d5a, Width::word, 0);
    set(memory, "scan-second", 0x19d5c, Width::word, 0);
    set(memory, "scan-third", 0x19d5e, Width::word, 0);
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
    set(memory, "scan-fraction-a", 0x19d81, Width::byte, 0);
    set(memory, "scan-fraction-b", 0x19d83, Width::byte, 0);
    const auto fraction = advance_deuteros_turn_fraction(third, memory);
    if (!fraction.accepted) throw std::runtime_error(fraction.error);
    for (unsigned i = 0; i < 98; ++i)
        set(memory, "scan-state-" + std::to_string(i), 0x13810 + i * 0xf6 + 0xf0, Width::byte, 0);
    const auto empty = advance_deuteros_turn_ship_scan(fraction, memory);
    assert(empty.accepted && !empty.ship_found && empty.index == 98 && empty.stop_before_address == 0x23232);
    const auto skipped = 0x13810U + 0xf6U;
    set(memory, "scan-skipped-state", skipped + 0xf0, Width::byte, 3);
    set(memory, "scan-skipped-flag", skipped + 0xf1, Width::byte, 0x80);
    const auto ship = 0x13810U + 2U * 0xf6U;
    set(memory, "scan-active-state", ship + 0xf0, Width::byte, 3);
    set(memory, "scan-active-flag", ship + 0xf1, Width::byte, 0);
    set(memory, "scan-active-route", ship + 0x36, Width::byte, 0x40);
    const auto revision = memory.revision();
    const auto found = advance_deuteros_turn_ship_scan(fraction, memory);
    assert(found.accepted && found.ship_found && found.index == 2 && found.ship_address == ship
        && found.timer_base == ship + 0x8c && found.destination_base == ship + 0x36
        && found.dbra_count == 95 && found.stop_before_address == 0x23224 && memory.revision() == revision);
    auto corrupt = memory;
    set(corrupt, "scan-corrupt", 0x231e0, Width::byte, *read(corrupt, 0x231e0, 1) ^ 1U);
    assert(!advance_deuteros_turn_ship_scan(fraction, corrupt).accepted);
}
} // namespace eon::test
