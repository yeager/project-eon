#pragma once

#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include "engine/deuteros_amiga_second_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_idle_first_training_queue(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "idle-first-pause", 0x20291, Width::byte, 1);
    set(memory, "idle-first-clock", 0x20278, Width::longword, 4);
    set(memory, "idle-first-input", 0x1ffd4, Width::word, 1);
    set(memory, "idle-first-countdown", 0x1c397, Width::byte, 2);
    set(memory, "idle-first-count", 0x19d5a, Width::word, 0);
    set(memory, "idle-first-timer", 0x19d64, Width::word, 12);
    set(memory, "idle-first-status", 0x2e432, Width::byte, 3);
    set(memory, "idle-second-count", 0x19d5c, Width::word, 2);
    set(memory, "idle-second-timer", 0x19d66, Width::word, 1);
    set(memory, "idle-second-team", 0x19dc6, Width::word, 0);
    set(memory, "idle-second-names", 0x1380e, Width::word, 0);
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2; clock.counter_after = 4;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 1;
    button.stop_before_address = 0x23f96;
    auto invalid = memory;
    set(invalid, "idle-first-expiry", 0x1c397, Width::byte, 1);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_idle_first_training_queue(clock, button, invalid).accepted
        && invalid.revision() == revision);
    auto active = memory;
    set(active, "idle-first-active", 0x19d5a, Width::word, 1);
    assert(!advance_deuteros_idle_first_training_queue(clock, button, active).accepted);
    const auto first = advance_deuteros_idle_first_training_queue(clock, button, memory);
    if (!first.accepted) throw std::runtime_error(first.error);
    assert(first.stop_before_address == 0x22f28 && first.status == 0
        && read(memory, 0x19d64, 2) == 0 && read(memory, 0x2e432, 1) == 0
        && read(memory, 0x1c397, 1) == 1);
    const auto second = advance_deuteros_second_training_queue(first, memory);
    if (!second.accepted) throw std::runtime_error(second.error);
    assert(second.status == 3 && second.team == 1 && read(memory, 0x19dc6, 2) == 1);
}
} // namespace eon::test
