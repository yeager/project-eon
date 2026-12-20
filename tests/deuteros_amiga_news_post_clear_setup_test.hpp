#pragma once

#include "deuteros_amiga_news_blt_bitmap_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_post_clear_setup(
    const eon::DeuterosAmigaNewsPostPlanarTerminatorEonResult& previous,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    const auto checksum = memory.checksum();
    auto detached = previous;
    detached.records_completed = 0;
    assert(!eon::advance_deuteros_amiga_news_post_clear_setup(detached, graphics, memory).accepted);
    auto wrong_graphics = graphics;
    wrong_graphics.library_token ^= 1U;
    assert(!eon::advance_deuteros_amiga_news_post_clear_setup(previous, wrong_graphics, memory).accepted);
    const auto result = eon::advance_deuteros_amiga_news_post_clear_setup(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News post-clear: " + result.error);
    assert(result.stop_before_address == 0x2e422 && result.vector_offset == -0x1e
        && result.a0 == 0x25620 && result.a1 == 0x12e3a && result.a6 == graphics.library_token
        && result.a2 == 0 && result.data == (std::array<std::uint32_t, 8>{0, 0, 0x40, 0x39, 0xf0, 0x60, 0xc0, 0xf})
        && !result.original_execution_observed && memory.checksum() == checksum);
    test_deuteros_amiga_news_blt_bitmap(result, clear, graphics, memory);
}
