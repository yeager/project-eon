#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_scan_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_remove_scan_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-remove-scan-return-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x1a376 + 22, W::word, 0xc002);
    write(0x1a376 + 12, W::byte, 7);
    write(0x197c2 + 8 + 7, W::byte, 0);
    write(0x137f7, W::byte, 0xff);
    write(0x1c374, W::word, 2);
    write(0x1378e, W::longword, 12345);
    DeuterosPostShipGroupEon caller;
    caller.accepted = true; caller.id = 1; caller.stop_before_address = 0x36262;
    const auto scan = advance_deuteros_post_ship_remove_scan(caller, memory);
    const auto nested = resume_deuteros_post_ship_remove_nested(scan, memory);
    assert(nested.accepted && nested.caller.id == 1 && nested.stop_before_address == 0x36288
        && read(memory, 0x197c2 + 8 + 7, 1) == 5 && read(memory, 0x1c374, 2) == 0);
    const auto result = finish_deuteros_post_ship_remove_scan(nested, memory);
    assert(result.accepted && result.stop_before_address == 0x362ac
        && read(memory, 0x39396, 2) == 4 && read(memory, 0x3939a, 2) == 7);
    write(0x1a376 + 22, W::word, 0xc080);
    const auto ignored = advance_deuteros_post_ship_remove_scan(caller, memory);
    assert(resume_deuteros_post_ship_remove_ignored(ignored).stop_before_address == 0x36288);
    assert(!resume_deuteros_post_ship_remove_nested(ignored, memory).accepted);
}
} // namespace eon::test
