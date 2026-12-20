#pragma once

#include "engine/deuteros_amiga_active_training_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_active_training_resume(const NativeRuntimeMemory& original) {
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
    set(memory, "resume-trainees", 0x19d5a, Width::word, 2);
    set(memory, "resume-timer", 0x19d64, Width::word, 1);
    set(memory, "resume-team", 0x19dfc, Width::word, 0);
    set(memory, "resume-names", 0x1380e, Width::word, 0);
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2; clock.counter_after = 4;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 1;
    button.stop_before_address = 0x23f96;
    const auto queue = advance_deuteros_active_training_queue(clock, button, memory);
    if (!queue.accepted) throw std::runtime_error(queue.error);
    auto existing = memory;
    set(existing, "resume-existing-name", 0x197c3, Width::byte, 1);
    set(existing, "resume-existing-progress", 0x197c4, Width::byte, 250);
    auto invalid = memory;
    set(invalid, "resume-corrupt", 0x22eca, Width::byte, *read(invalid, 0x22eca, 1) ^ 1U);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_active_training_resume(queue, invalid).accepted && invalid.revision() == revision);
    const auto resumed = advance_deuteros_active_training_resume(queue, memory);
    if (!resumed.accepted) throw std::runtime_error(resumed.error);
    assert(resumed.stop_before_address == 0x22f28 && resumed.status == 3 && !resumed.remaining
        && read(memory, 0x197c2, 1) == 0xc1 && read(memory, 0x197c3, 1) == 1
        && read(memory, 0x197c4, 1) == 1 && read(memory, 0x197c5, 1) == read(original, 0x22dfa, 1)
        && read(memory, 0x19d5a, 2) == 0
        && read(memory, 0x19d64, 2) == 0 && read(memory, 0x39396, 2) == 1);
    const auto overflow = advance_deuteros_active_training_resume(queue, existing);
    if (!overflow.accepted) throw std::runtime_error(overflow.error);
    assert(overflow.status == 2 && overflow.remaining == 2 && read(existing, 0x197c4, 1) == 250
        && read(existing, 0x19d5a, 2) == 2 && read(existing, 0x19d64, 2) == 4);
}
} // namespace eon::test
