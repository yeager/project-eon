#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_reinitialize_fields_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_reinitialize_fields(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-fields-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1965a + 5, W::byte, 0);
    write(0x1a176, W::byte, 1);
    write(0x13810 + 0xee, W::byte, 0);
    DeuterosPostTimerEon timer;
    timer.accepted = true; timer.index = 0; timer.stop_before_address = 0x38eb2;
    DeuterosPostShipGroupEon saved;
    saved.accepted = true; saved.index = 0; saved.id = 1; saved.mapping = 5;
    const auto prefix = begin_deuteros_post_ship_reinitialize(timer, saved, memory);
    assert(prefix.accepted);
    write(0x19722, W::byte, 2);
    write(0x1a379, W::byte, 1);
    write(0x1bf38 + 5 * 2, W::word, 0x1234);
    const auto done = finish_deuteros_post_ship_reinitialize_fields(prefix, memory);
    assert(done.accepted && done.stop_before_address == 0x38ef0
        && done.timer.index == 0 && read(memory, 0x13810 + 0x8c, 2) == 0xffff
        && read(memory, 0x13810 + 0xf0, 1) == 2 && read(memory, 0x13810 + 0x90, 2) == 0x1234
        && read(memory, 0x1305e, 2) == 31);
}
} // namespace eon::test
