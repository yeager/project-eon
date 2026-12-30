#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_reinitialize_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_reinitialize_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-reinit-return-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 2);
    write(0x196fc, W::byte, 3);
    write(0x1970d, W::byte, 0);
    DeuterosPostShipReinitializeEon fields;
    fields.accepted = true; fields.stop_before_address = 0x38ef0; fields.id = 1; fields.mapping = 9;
    fields.timer.accepted = true; fields.timer.index = 2;
    const auto returned = return_deuteros_post_ship_reinitialize(fields, memory);
    assert(returned.accepted && returned.stop_before_address == 0x38f00
        && read(memory, 0x13810, 2) == 0xffff && read(memory, 0x13810 + 0xee, 1) == 9);
    fields.timer = returned; fields.stop_before_address = returned.stop_before_address;
    const auto resumed = resume_deuteros_post_ship_reinitialize(fields, memory);
    assert(resumed.accepted && resumed.index == 2 && resumed.stop_before_address == 0x38f28
        && read(memory, 0x196fc, 1) == 4 && read(memory, 0x1970d, 1) == 2
        && read(memory, 0x21130, 4) == 0x13810);
}
} // namespace eon::test
