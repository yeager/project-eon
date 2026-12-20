#pragma once

#include "engine/deuteros_amiga_turn_fraction_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_fraction(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "fraction-pause", 0x20291, Width::byte, 1);
    set(memory, "fraction-clock", 0x20278, Width::longword, 4);
    set(memory, "fraction-input", 0x1ffd4, Width::word, 1);
    set(memory, "fraction-countdown", 0x1c397, Width::byte, 0);
    set(memory, "fraction-first", 0x19d5a, Width::word, 0);
    set(memory, "fraction-second", 0x19d5c, Width::word, 0);
    set(memory, "fraction-third", 0x19d5e, Width::word, 0);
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
    for (unsigned flags = 0; flags < 4; ++flags) {
        auto next = memory;
        const unsigned a = flags & 1U ? 0xffU : 0x7fU;
        const unsigned b = flags & 2U ? 0x80U : 0U;
        set(next, "fraction-a", 0x19d81, Width::byte, a);
        set(next, "fraction-b", 0x19d83, Width::byte, b);
        const auto result = advance_deuteros_turn_fraction(third, next);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.carry_flags == flags && result.stop_before_address == (flags ? 0x230f4U : 0x231e0U)
            && read(next, 0x19d81, 1) == ((a + 128U) & 255U)
            && read(next, 0x19d83, 1) == ((b + 128U) & 255U));
    }
    auto corrupt = memory;
    set(corrupt, "fraction-corrupt", 0x230ce, Width::byte, *read(corrupt, 0x230ce, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_turn_fraction(third, corrupt).accepted && corrupt.revision() == revision);
}
} // namespace eon::test
