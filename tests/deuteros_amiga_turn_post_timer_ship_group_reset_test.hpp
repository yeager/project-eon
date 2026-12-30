#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_group_reset_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_group_reset(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-reset-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x196fb, W::byte, 0);
    write(0x1c385, W::byte, 1);
    write(0x1c2d7, W::byte, 0);
    DeuterosPostShipGroupEon counter;
    counter.accepted = true; counter.active_bit_was_set = true; counter.group = 1;
    counter.counter_address = 0x196fb; counter.stop_before_address = 0x35c5c;
    const auto done = advance_deuteros_post_ship_group_reset(counter, memory);
    assert(done.accepted && done.stop_before_address == 0x36078 && read(memory, 0x1c2d7, 1) == 1);
    write(0x1c385, W::byte, 0);
    const auto revision = memory.revision();
    assert(!advance_deuteros_post_ship_group_reset(counter, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
