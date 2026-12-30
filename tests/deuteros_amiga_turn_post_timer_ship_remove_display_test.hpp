#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_display_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_remove_display(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-remove-display-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x197c2 + 7, W::byte, 5);
    write(0x137f7, W::byte, 0);
    write(0x1378e, W::longword, 12345);
    write(0x1c2e2, W::byte, 0x5a);
    write(0x39396, W::word, 2);
    DeuterosPostShipGroupEon group;
    group.accepted = true; group.id = 1; group.stop_before_address = 0x36200;
    auto bad = memory;
    assert(bad.apply({"post-remove-display-bad", true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c9}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto revision = bad.revision();
    assert(!advance_deuteros_post_ship_remove_display(group, bad).accepted && bad.revision() == revision);
    const auto result = advance_deuteros_post_ship_remove_display(group, memory);
    assert(result.accepted && result.stop_before_address == 0x36262
        && read(memory, 0x1c2da, 1) == 0x5a && read(memory, 0x3939e, 1) == 1
        && read(memory, 0x1c334, 2) == 123);
}
} // namespace eon::test
