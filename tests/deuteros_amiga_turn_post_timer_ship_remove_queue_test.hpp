#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_remove_queue(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-remove-queue-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x1c374, W::word, 9);
    write(0x137f8, W::byte, 0xff);
    write(0x197c2 + 8 * 8 + 7, W::byte, 0);
    DeuterosPostShipGroupEon group;
    group.accepted = true; group.id = 9; group.stop_before_address = 0x3625c;
    const auto result = advance_deuteros_post_ship_remove_queue(group, memory);
    assert(result.accepted && result.stop_before_address == 0x36200
        && read(memory, 0x1c374, 2) == 0 && read(memory, 0x137f8, 1) == 0xfe
        && read(memory, 0x197c2 + 8 * 8 + 7, 1) == 5);
    group.id = 0;
    const auto revision = memory.revision();
    assert(!advance_deuteros_post_ship_remove_queue(group, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
