#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_timer_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_timer_resume(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-timer-resume-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 2);
    write(0x1c38f, W::byte, 4);
    for (unsigned i = 0; i < 9; ++i) write(0x1c282 + 2 * i, W::word, 5);
    DeuterosPostTimerEon initialized;
    initialized.accepted = true; initialized.index = 2; initialized.stop_before_address = 0x38f7a;
    const auto resumed = resume_deuteros_post_ship_timer_scan(initialized, memory);
    assert(resumed.accepted && resumed.stop_before_address == 0x38cfe
        && read(memory, 0x1c282, 2) == 5 && read(memory, 0x1c286, 2) == 5
        && read(memory, 0x1c288, 2) == 4 && read(memory, 0x1c28a, 2) == 5);
    initialized.index = 3;
    const auto revision = memory.revision();
    assert(!resume_deuteros_post_ship_timer_scan(initialized, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
