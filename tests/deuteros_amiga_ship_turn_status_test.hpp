#pragma once

#include "engine/deuteros_amiga_ship_turn_status_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_ship_turn_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "ship-status-pause", 0x20291, Width::byte, 1);
    set(memory, "ship-status-clock", 0x20278, Width::longword, 4);
    set(memory, "ship-status-input", 0x1ffd4, Width::word, 1);
    set(memory, "ship-status-countdown", 0x1c397, Width::byte, 0);
    set(memory, "ship-status-first", 0x19d5a, Width::word, 0);
    set(memory, "ship-status-second", 0x19d5c, Width::word, 0);
    set(memory, "ship-status-third", 0x19d5e, Width::word, 0);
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
    set(memory, "ship-status-fraction-a", 0x19d81, Width::byte, 0);
    set(memory, "ship-status-fraction-b", 0x19d83, Width::byte, 0);
    const auto fraction = advance_deuteros_turn_fraction(third, memory);
    if (!fraction.accepted) throw std::runtime_error(fraction.error);
    set(memory, "ship-status-state", 0x13900, Width::byte, 3);
    set(memory, "ship-status-flags", 0x13901, Width::byte, 0);
    set(memory, "ship-status-route", 0x13846, Width::byte, 0x40);
    set(memory, "ship-status-factor", 0x1389f, Width::byte, 2);
    set(memory, "ship-status-mask", 0x138a0, Width::word, 0x12);
    set(memory, "ship-status-timer-a", 0x138a2, Width::word, 0x8005);
    set(memory, "ship-status-timer-b", 0x138a4, Width::word, 0);
    set(memory, "ship-status-param-a", 0x1c39a, Width::word, 0x0102);
    set(memory, "ship-status-param-b", 0x1c3a0, Width::word, 0x0103);
    set(memory, "ship-status-dest-a", 0x1384a, Width::word, 10);
    set(memory, "ship-status-dest-b", 0x13850, Width::word, 20);
    set(memory, "ship-status-seed", 0x1f42a, Width::word, 0);
    set(memory, "ship-status-table", 0x20aa6, Width::word, 5);
    set(memory, "ship-status-random-clock", 0x20284, Width::longword, 0);
    const auto scan = advance_deuteros_turn_ship_scan(fraction, memory);
    if (!scan.accepted || !scan.ship_found) throw std::runtime_error("ship scan failed");
    auto corrupt = memory;
    set(corrupt, "ship-status-corrupt", 0x23234, Width::byte, *read(corrupt, 0x23234, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_ship_turn_status(scan, corrupt).accepted && corrupt.revision() == revision);
    const auto result = advance_deuteros_ship_turn_status(scan, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.stop_before_address == 0x23228 && read(memory, 0x138a2, 2) == 0x8003
        && read(memory, 0x138a4, 2) == 0x803d && read(memory, 0x1384a, 2) == 12
        && read(memory, 0x13850, 2) == 22 && read(memory, 0x1f42a, 2) == 5);
}
} // namespace eon::test
