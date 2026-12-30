#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_gate_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_ship_gate(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-gate-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c282, W::word, 1);
    write(0x1c270, W::word, 0);
    write(0x1965a, W::byte, 1);
    write(0x13810 + 0xee, W::byte, 8);
    write(0x1be90, W::byte, 1);
    write(0x1f42a, W::word, 0);
    write(0x20284, W::word, 0);
    write(0x20aa6, W::word, 4);
    DeuterosPostTimerEon timer;
    timer.accepted = true; timer.index = 0; timer.stop_before_address = 0x38d16;
    auto declined = memory;
    const auto no = advance_deuteros_post_timer_ship_gate(timer, declined);
    assert(no.accepted && no.stop_before_address == 0x38e16
        && read(declined, 0x1c282, 2) == 0 && read(declined, 0x1f42a, 2) == 4);
    write(0x20aa6, W::word, 3);
    const auto yes = advance_deuteros_post_timer_ship_gate(timer, memory);
    assert(yes.accepted && yes.stop_before_address == 0x3601a
        && read(memory, 0x1c282, 2) == 1 && read(memory, 0x1f42a, 2) == 3);
    write(0x1be90, W::byte, 0);
    const auto direct = advance_deuteros_post_timer_ship_gate(timer, memory);
    assert(direct.accepted && direct.stop_before_address == 0x3601a && read(memory, 0x1f42a, 2) == 3);
}
} // namespace eon::test
