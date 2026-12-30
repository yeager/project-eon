#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_timer_init_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_timer_init(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-timer-init-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 2);
    write(0x1c274, W::word, 9);
    write(0x1c13d, W::byte, 2);
    write(0x1c13c, W::byte, 1);
    write(0x21130, W::longword, 0x13810);
    DeuterosPostTimerEon returned;
    returned.accepted = true; returned.index = 2; returned.stop_before_address = 0x38f28;
    const auto result = initialize_deuteros_post_ship_timer(returned, memory);
    assert(result.accepted && result.stop_before_address == 0x38f7a
        && read(memory, 0x13810 + 0xf2, 2) == 50 && read(memory, 0x1c298, 2) == 0
        && read(memory, 0x1c1d5, 1) == 0 && read(memory, 0x1c13d, 1) == 0);
    for (unsigned i = 0; i < 10; ++i) write(0x1c13c + 4 * i, W::longword, 0);
    const auto empty = initialize_deuteros_post_ship_timer(returned, memory);
    assert(empty.accepted && empty.stop_before_address == 0x38062
        && read(memory, 0x13810 + 0xf2, 2) == 50);
}
} // namespace eon::test
