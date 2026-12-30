#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_mapping_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_mapping(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-mapping-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c270, W::word, 0);
    write(0x1965a, W::byte, 2);
    write(0x19646, W::word, 0);
    write(0x13024, W::word, 0xffff);
    write(0x13810 + 0xf6 + 0xef, W::byte, 2);
    write(0x19724, W::byte, 4);
    write(0x1a376 + 24 + 3, W::byte, 1);
    write(0x1a376 + 24 + 2, W::byte, 0);
    DeuterosPostShipGroupEon group;
    group.accepted = true; group.index = 0; group.mapping = 0; group.id = 2; group.group = 0;
    group.stop_before_address = 0x36078;
    const auto call = advance_deuteros_post_ship_mapping(group, memory);
    assert(call.accepted && call.stop_before_address == 0x36210
        && read(memory, 0x13024, 2) == 0xfffd && read(memory, 0x19724, 1) == 2);
    write(0x1a376 + 24 + 3, W::byte, 0);
    group.active_bit_was_set = true;
    const auto direct = advance_deuteros_post_ship_mapping(group, memory);
    assert(direct.accepted && direct.stop_before_address == 0x360fe);
    // The mask is a big-endian word. Register BCLR uses bit modulo 32,
    // and bits 16..31 disappear when the low word is stored.
    group.active_bit_was_set = false;
    for (const unsigned bit : {0U, 8U, 16U}) {
        group.id = bit + 1U;
        write(0x1965a, W::byte, group.id);
        write(0x13024, W::word, 0xffff);
        const auto result = advance_deuteros_post_ship_mapping(group, memory);
        const auto expected = bit < 16 ? 0xffffU & ~(1U << bit) : 0xffffU;
        assert(result.accepted && read(memory, 0x13024, 2) == expected);
        assert(read(memory, 0x13024, 1) == (expected >> 8U));
        assert(read(memory, 0x13025, 1) == (expected & 0xffU));
    }
}
} // namespace eon::test
