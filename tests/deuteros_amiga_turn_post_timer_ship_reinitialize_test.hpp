#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_reinitialize_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_reinitialize(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-reinit-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1965a + 5, W::byte, 0);
    write(0x1a176, W::byte, 1);
    write(0x13810 + 0xee, W::byte, 0);
    DeuterosPostTimerEon returned;
    returned.accepted = true; returned.index = 0; returned.stop_before_address = 0x38eb2;
    DeuterosPostShipGroupEon saved;
    saved.accepted = true; saved.index = 0; saved.id = 1; saved.mapping = 5;
    auto bad = memory;
    assert(bad.apply({"post-ship-reinit-bad", true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13810 + 0xee}, W::byte,
            NativeRuntimeByteOrder::big_endian, 9}}}).accepted);
    const auto revision = bad.revision();
    assert(!begin_deuteros_post_ship_reinitialize(returned, saved, bad).accepted && bad.revision() == revision);
    const auto result = begin_deuteros_post_ship_reinitialize(returned, saved, memory);
    assert(result.accepted && result.stop_before_address == 0x2fdd2 && result.timer.index == 0
        && read(memory, 0x1965a + 5, 1) == 1 && read(memory, 0x19722 + 5, 1) == 5
        && read(memory, 0x13810 + 0xef, 1) == 5 && read(memory, 0x13810 + 0x7d, 1) == 0);
}
} // namespace eon::test
