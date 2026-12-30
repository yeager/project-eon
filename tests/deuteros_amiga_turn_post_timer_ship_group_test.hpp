#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_group_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_group(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-group-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c270, W::word, 42);
    write(0x1965a + 42, W::byte, 1);
    write(0x1c3b8, W::byte, 42);
    write(0x1c3b9, W::byte, 4);
    DeuterosPostShipDispatchPrefixEon prefix;
    prefix.accepted = true; prefix.index = 0; prefix.id = 1; prefix.stop_before_address = 0x3602e;
    const auto inactive = advance_deuteros_post_ship_group(prefix, memory);
    assert(inactive.accepted && inactive.group == 1 && inactive.counter_address == 0x19704
        && inactive.stop_before_address == 0x36064);
    prefix.active_bit_was_set = true;
    const auto active = advance_deuteros_post_ship_group(prefix, memory);
    assert(active.accepted && active.group == 1 && active.counter_address == 0x196fb);
    write(0x1965a + 42, W::byte, 0);
    assert(advance_deuteros_post_ship_group(prefix, memory).stop_before_address == 0x36042);
    write(0x1965a + 42, W::byte, 2);
    assert(!advance_deuteros_post_ship_group(prefix, memory).accepted);
}
} // namespace eon::test
