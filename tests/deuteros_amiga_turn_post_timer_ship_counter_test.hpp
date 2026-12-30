#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_counter_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_counter(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-counter-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c270, W::word, 0);
    write(0x1965a, W::byte, 1);
    write(0x196fa, W::byte, 2);
    DeuterosPostShipGroupEon group;
    group.accepted = true; group.index = 0; group.mapping = 0; group.id = 1; group.group = 0;
    group.active_bit_was_set = true; group.counter_address = 0x196fa; group.stop_before_address = 0x36064;
    auto first = advance_deuteros_post_ship_counter(group, memory);
    assert(first.accepted && first.stop_before_address == 0x36078 && read(memory, 0x196fa, 1) == 1);
    auto second = advance_deuteros_post_ship_counter(group, memory);
    assert(second.accepted && second.stop_before_address == 0x35c5c && read(memory, 0x196fa, 1) == 0);
    group.active_bit_was_set = false; group.counter_address = 0x19703;
    write(0x19703, W::byte, 1);
    const auto inactive = advance_deuteros_post_ship_counter(group, memory);
    assert(inactive.accepted && inactive.stop_before_address == 0x36078 && read(memory, 0x19703, 1) == 0);
    group.counter_address = 0;
    const auto revision = memory.revision();
    assert(!advance_deuteros_post_ship_counter(group, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
