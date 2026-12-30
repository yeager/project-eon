#pragma once

#include "engine/deuteros_amiga_post_timer_empty_bitmap_graphics_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_empty_bitmap_graphics(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-empty-bitmap-graphics-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x38cb8, W::word, 1);
    write(0x1c396, W::byte, 0);
    write(0x3f752, W::byte, 0);
    write(0x3f7fa, W::longword, 0x1234);
    write(0x3f7be, W::word, 0);
    write(0x20a28, W::word, 3);
    write(0x20a2a, W::word, 4);
    DeuterosPostTimerEon ui;
    ui.accepted = true; ui.index = 1; ui.stop_before_address = 0x3fbf8;
    const auto draw = draw_deuteros_post_timer_empty_bitmap(ui, memory);
    assert(draw.accepted && draw.stop_before_address == 0x41a68 && draw.draw_value == 3
        && draw.draw_detail == 4 && read(memory, 0x3f7ec, 4) == 0x1234
        && read(memory, 0x3f7be, 2) == 8);
}
} // namespace eon::test
