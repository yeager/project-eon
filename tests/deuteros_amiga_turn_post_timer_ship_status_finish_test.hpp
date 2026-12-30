#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_status_finish(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-status-finish-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 0);
    write(0x1c270, W::word, 5);
    write(0x1965a + 5, W::byte, 1);
    write(0x13810 + 0xee, W::byte, 8);
    write(0x13810 + 0xef, W::byte, 3);
    write(0x13810 + 0x80, W::byte, 1);
    write(0x1378e, W::longword, 12345);
    DeuterosPostShipStatusScanEon scan;
    scan.accepted = true; scan.stop_before_address = 0x36156;
    scan.caller.accepted = true; scan.caller.id = 1; scan.caller.index = 0;
    const auto done = finish_deuteros_post_ship_status(scan, memory);
    assert(done.accepted && done.stop_before_address == 0x36184 && done.id == 1
        && read(memory, 0x1965a + 5, 1) == 0 && read(memory, 0x13810 + 0xee, 1) == 0
        && read(memory, 0x13810 + 0x80, 1) == 1 && read(memory, 0x39396, 2) == 7
        && read(memory, 0x3939a, 2) == 3);
    auto returned = return_deuteros_post_ship_status(done, memory);
    assert(returned.accepted && returned.index == 0 && returned.stop_before_address == 0x38eb2);
    auto stale = done; stale.index = 1;
    assert(!return_deuteros_post_ship_status(stale, memory).accepted);
}
} // namespace eon::test
