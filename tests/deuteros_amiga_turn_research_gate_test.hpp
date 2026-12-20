#pragma once

#include "engine/deuteros_amiga_turn_research_gate_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_research_gate(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "gate-pause", 0x20291, Width::byte, 1);
    set(memory, "gate-clock", 0x20278, Width::longword, 4);
    set(memory, "gate-input", 0x1ffd4, Width::word, 1);
    set(memory, "gate-countdown", 0x1c397, Width::byte, 0);
    set(memory, "gate-first", 0x19d5a, Width::word, 0);
    set(memory, "gate-second", 0x19d5c, Width::word, 0);
    set(memory, "gate-third", 0x19d5e, Width::word, 0);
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
    set(memory, "gate-fraction-a", 0x19d81, Width::byte, 0);
    set(memory, "gate-fraction-b", 0x19d83, Width::byte, 0);
    const auto fraction = advance_deuteros_turn_fraction(third, memory);
    if (!fraction.accepted) throw std::runtime_error(fraction.error);
    for (unsigned i = 0; i < 98; ++i)
        set(memory, "gate-state-" + std::to_string(i), 0x13810 + i * 0xf6 + 0xf0, Width::byte, 0);
    const auto scan = advance_deuteros_turn_ship_scan(fraction, memory);
    if (!scan.accepted || scan.ship_found) throw std::runtime_error("ship scan failed");
    set(memory, "gate-open", 0x38cba, Width::word, 0);
    const auto open = advance_deuteros_turn_research_gate(scan, memory);
    assert(open.accepted && !open.interrupted && open.stop_before_address == 0x23cf2);
    set(memory, "gate-interrupted", 0x38cba, Width::byte, 1);
    const auto closed = advance_deuteros_turn_research_gate(scan, memory);
    assert(closed.accepted && closed.interrupted && closed.stop_before_address == 0x23cf0);
    auto patched = memory;
    set(patched, "gate-vector-patched", 0x79e7a, Width::byte, *read(patched, 0x79e7a, 1) ^ 1U);
    const auto revision = patched.revision();
    assert(!advance_deuteros_turn_research_gate(scan, patched).accepted && patched.revision() == revision);
}
} // namespace eon::test
