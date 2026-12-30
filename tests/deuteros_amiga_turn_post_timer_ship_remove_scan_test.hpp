#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_remove_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-remove-scan-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    DeuterosPostShipGroupEon caller;
    caller.accepted = true; caller.id = 1; caller.stop_before_address = 0x36262;
    write(0x1a376 + 22, W::word, 0xc009);
    const auto call = advance_deuteros_post_ship_remove_scan(caller, memory);
    assert(call.accepted && call.stop_before_address == 0x36188 && call.argument == 9 && call.caller.id == 1);
    for (const unsigned word : {0U, 0x8009U, 0x4009U}) {
        write(0x1a376 + 22, W::word, word);
        const auto direct = advance_deuteros_post_ship_remove_scan(caller, memory);
        assert(direct.accepted && direct.stop_before_address == 0x36288);
    }
    write(0x1a376 + 22, W::word, 0xc080);
    const auto signed_argument = advance_deuteros_post_ship_remove_scan(caller, memory);
    assert(signed_argument.accepted && signed_argument.stop_before_address == 0x36188
        && signed_argument.argument == 0x80);
}
} // namespace eon::test
