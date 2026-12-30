#pragma once

#include "engine/deuteros_amiga_post_timer_empty_bitmap_draw_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_empty_bitmap_draw(
    const NativeRuntimeMemory& original, const DeuterosAmigaGraphicsEonCheckpoint& graphics) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    using W = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch setup{"test-post-empty-draw-setup-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&setup](std::uint32_t at, W width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x38cb8, W::word, 1);
    put(0x410d8, W::longword, graphics.display_base);
    put(0x20a28, W::word, 0x35);
    put(0x20a2a, W::word, 0x330);
    for (unsigned row = 0; row < 16; ++row)
        for (unsigned column = 0; column < 3; ++column)
            for (unsigned plane = 0; plane < 4; ++plane)
                put(graphics.display_base + 0x783U + row * 0x28U + column + plane * 0x1f40U, W::byte, 0);
    assert(memory.apply(setup).accepted);
    DeuterosPostTimerEmptyBitmapGraphicsEon call;
    call.accepted = true; call.index = 1; call.draw_value = 0x35;
    call.draw_detail = 0x330; call.stop_before_address = 0x41a68;
    const auto before = memory.checksum();
    auto stale = call; stale.draw_detail = 0x331;
    assert(!draw_deuteros_post_timer_empty_bitmap_image(stale, graphics, memory).accepted);
    assert(memory.checksum() == before);
    const auto drawn = draw_deuteros_post_timer_empty_bitmap_image(call, graphics, memory);
    assert(drawn.accepted && drawn.eon_copied && !drawn.original_execution_observed
        && drawn.source == 0x66da6 && drawn.destination == graphics.display_base + 0x783
        && drawn.copied_bytes == 192 && drawn.stop_before_address == 0x36494);
    for (unsigned row = 0; row < 16; ++row)
        for (unsigned column = 0; column < 3; ++column)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto from = original.read_linear_range(drawn.source + row * 0x70U + column * 4U + plane, 1);
                const auto to = memory.read_linear_range(drawn.destination + row * 0x28U + column + plane * 0x1f40U, 1);
                assert(from && to && (*from)[0] == (*to)[0]);
            }
    const auto set_mapping = [&memory](unsigned value) {
        assert(memory.apply({"test-post-empty-draw-mapping-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c272}, W::word,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set_mapping(9);
    const auto resumed = return_deuteros_post_timer_empty_bitmap_draw(drawn, memory);
    assert(resumed.accepted && resumed.index == 1 && resumed.stop_before_address == 0x38f7a);
    set_mapping(0);
    const auto zero = return_deuteros_post_timer_empty_bitmap_draw(drawn, memory);
    assert(zero.accepted && zero.index == 1 && zero.stop_before_address == 0x38062);
    auto detached = drawn; detached.eon_copied = false;
    assert(!return_deuteros_post_timer_empty_bitmap_draw(detached, memory).accepted);
}
} // namespace eon::test
