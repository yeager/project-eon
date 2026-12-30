#pragma once

#include "engine/deuteros_amiga_post_timer_empty_bitmap_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_empty_bitmap(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-empty-bitmap-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 1);
    for (unsigned i = 0; i < 10; ++i) write(0x1c13c + i * 4, W::longword, 0);
    write(0x1c396, W::byte, 1);
    DeuterosPostTimerEon returned;
    returned.accepted = true; returned.index = 1; returned.stop_before_address = 0x38062;
    const auto ui = advance_deuteros_post_timer_empty_bitmap_ui(returned, memory);
    assert(ui.accepted && ui.stop_before_address == 0x3fbf8 && read(memory, 0x1c396, 1) == 0);
    write(0x1c13c, W::byte, 1);
    const auto revision = memory.revision();
    assert(!advance_deuteros_post_timer_empty_bitmap_ui(returned, memory).accepted && memory.revision() == revision);
}
} // namespace eon::test
