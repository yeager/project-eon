#pragma once

#include "engine/deuteros_amiga_ship_turn_resume_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_ship_turn_resume(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "resume-pause", 0x20291, Width::byte, 1);
    set(memory, "resume-clock", 0x20278, Width::longword, 4);
    set(memory, "resume-input", 0x1ffd4, Width::word, 1);
    set(memory, "resume-countdown", 0x1c397, Width::byte, 0);
    set(memory, "resume-first", 0x19d5a, Width::word, 0);
    set(memory, "resume-second", 0x19d5c, Width::word, 0);
    set(memory, "resume-third", 0x19d5e, Width::word, 0);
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
    set(memory, "resume-fraction-a", 0x19d81, Width::byte, 0);
    set(memory, "resume-fraction-b", 0x19d83, Width::byte, 0);
    const auto fraction = advance_deuteros_turn_fraction(third, memory);
    if (!fraction.accepted) throw std::runtime_error(fraction.error);
    for (unsigned i = 0; i < 98; ++i)
        set(memory, "resume-state-" + std::to_string(i), 0x13810 + i * 0xf6 + 0xf0, Width::byte, 0);
    const auto activate = [&set](NativeRuntimeMemory& target, unsigned index) {
        const auto ship = 0x13810U + index * 0xf6U;
        const auto suffix = std::to_string(index);
        set(target, "resume-active-" + suffix, ship + 0xf0, Width::byte, 3);
        set(target, "resume-flags-" + suffix, ship + 0xf1, Width::byte, 0);
        set(target, "resume-route-" + suffix, ship + 0x36, Width::byte, 0);
        set(target, "resume-mask-" + suffix, ship + 0x90, Width::word, 0);
    };
    activate(memory, 0); activate(memory, 97);
    const auto scan = advance_deuteros_turn_ship_scan(fraction, memory);
    if (!scan.accepted || scan.index != 0) throw std::runtime_error("initial scan failed");
    const auto status = advance_deuteros_ship_turn_status(scan, memory);
    if (!status.accepted) throw std::runtime_error(status.error);
    const auto revision = memory.revision();
    const auto last = advance_deuteros_ship_turn_resume(status, memory);
    assert(last.accepted && last.ship_found && last.index == 97 && last.dbra_count == 0
        && last.stop_before_address == 0x23224 && memory.revision() == revision);
    const auto last_status = advance_deuteros_ship_turn_status(last, memory);
    if (!last_status.accepted) throw std::runtime_error(last_status.error);
    const auto done = advance_deuteros_ship_turn_resume(last_status, memory);
    assert(done.accepted && !done.ship_found && done.index == 98 && done.dbra_count == 0xffff
        && done.stop_before_address == 0x23232);
    auto corrupt = memory;
    set(corrupt, "resume-corrupt", 0x23228, Width::byte, *read(corrupt, 0x23228, 1) ^ 1U);
    assert(!advance_deuteros_ship_turn_resume(status, corrupt).accepted);
}
} // namespace eon::test
