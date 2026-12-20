#pragma once

#include "engine/deuteros_amiga_news_post_planar_terminator_eon.hpp"
#include "deuteros_amiga_news_post_clear_setup_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_post_planar_terminator(
    const eon::DeuterosAmigaNewsPostPlanarLoopEonResult& previous,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto next = memory;
    auto detached = previous;
    detached.remaining_counter = 0;
    assert(!advance_deuteros_amiga_news_post_planar_terminator(detached, graphics, next).accepted
        && next.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_post_planar_terminator(previous, graphics, next);
    if (!result.accepted) throw std::runtime_error("Deuteros News terminator: " + result.error);
    assert(result.records_completed == 12 && result.stop_before_address == 0x39738
        && !result.original_execution_observed && read(next, 0x3939e, 1) == 0
        && read(next, 0x1f98e, 1) == 0 && read(next, 0x1f974, 4) == 0x265c0
        && memory.checksum() == checksum);
    test_deuteros_amiga_news_post_clear_setup(result, clear, graphics, next);
}
