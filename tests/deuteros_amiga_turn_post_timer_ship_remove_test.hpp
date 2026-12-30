#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_remove(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-remove-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c270, W::word, 0);
    write(0x1965a, W::byte, 1);
    write(0x1a376 + 3, W::byte, 1);
    write(0x1301e, W::word, 0xffff);
    write(0x1305e, W::word, 0xffff);
    DeuterosPostShipGroupEon group;
    group.accepted = true; group.index = 0; group.mapping = 0; group.id = 1;
    group.stop_before_address = 0x36210;
    const auto done = advance_deuteros_post_ship_remove_prefix(group, memory);
    assert(done.accepted && done.stop_before_address == 0x3625c
        && read(memory, 0x1a376 + 3, 1) == 0 && read(memory, 0x1301e, 2) == 0xffef
        && read(memory, 0x1305e, 2) == 0xffef);
    group.id = 2;
    const auto revision = memory.revision();
    assert(!advance_deuteros_post_ship_remove_prefix(group, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
