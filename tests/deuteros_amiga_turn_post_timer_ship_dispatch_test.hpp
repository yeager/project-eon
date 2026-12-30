#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_dispatch_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_dispatch(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-dispatch-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c270, W::word, 0);
    write(0x1965a, W::byte, 1);
    write(0x13810 + 0xee, W::byte, 8);
    write(0x1c372, W::byte, 0);
    write(0x1c374, W::word, 1);
    write(0x1970c, W::byte, 0xff);
    DeuterosPostTimerEon gate;
    gate.accepted = true; gate.index = 0; gate.stop_before_address = 0x3601a;
    auto busy = memory;
    assert(busy.apply({"post-ship-dispatch-busy", true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c372}, W::byte,
            NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    const auto revision = busy.revision();
    assert(!advance_deuteros_post_ship_dispatch_prefix(gate, busy).accepted && busy.revision() == revision);
    const auto prefix = advance_deuteros_post_ship_dispatch_prefix(gate, memory);
    assert(prefix.accepted && prefix.active_bit_was_set && prefix.id == 1
        && prefix.stop_before_address == 0x3602e && read(memory, 0x1970c, 1) == 0xfd);
    const auto again = advance_deuteros_post_ship_dispatch_prefix(gate, memory);
    assert(again.accepted && !again.active_bit_was_set && read(memory, 0x1970c, 1) == 0xfd);
}
} // namespace eon::test
