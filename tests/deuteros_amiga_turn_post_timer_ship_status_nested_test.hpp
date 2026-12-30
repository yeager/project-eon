#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_nested_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_status_nested(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-nested-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    const auto ship = 0x13810U;
    write(ship + 0x80, W::byte, 0);
    for (unsigned i = 0; i < 4; ++i) write(ship + 0x84 + 2 * i, W::word, 0);
    write(ship, W::word, 0x8001);
    write(ship + 0x84, W::word, 2);
    write(ship + 0x88, W::word, 0x0080);
    write(0x197c2 + 8 + 7, W::byte, 0);
    write(0x137f7, W::byte, 0xff);
    write(0x1378e, W::longword, 12345);
    DeuterosPostShipGroupEon caller;
    caller.accepted = true; caller.id = 1; caller.stop_before_address = 0x360fe;
    const auto first = advance_deuteros_post_ship_status_scan(caller, memory);
    assert(first.accepted && first.index == 0 && first.argument == 2);
    auto next = resume_deuteros_post_ship_status_scan_nested(first, memory);
    assert(next.accepted && next.caller.id == 1 && next.index == 2 && next.argument == 0x80
        && read(memory, 0x197c2 + 8 + 7, 1) == 5);
    next = resume_deuteros_post_ship_status_scan_ignored(next, memory);
    assert(next.accepted && next.stop_before_address == 0x36156);
    auto bad = first; bad.argument = 0x102;
    const auto revision = memory.revision();
    assert(!resume_deuteros_post_ship_status_scan_nested(bad, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
