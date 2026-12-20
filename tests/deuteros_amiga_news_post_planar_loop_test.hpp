#pragma once

#include "engine/deuteros_amiga_news_post_planar_loop_eon.hpp"
#include "deuteros_amiga_news_post_planar_terminator_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_post_planar_loop(
    const eon::DeuterosAmigaNewsPostPlanarEonResult& previous,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto next = memory;
    auto detached = previous;
    detached.cleared_bytes = 0;
    assert(!advance_deuteros_amiga_news_post_planar_loop(detached, graphics, next).accepted
        && next.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_post_planar_loop(previous, graphics, next);
    if (!result.accepted) throw std::runtime_error("Deuteros News post-planar loop: " + result.error);
    assert(result.stop_before_address == 0x396ec && result.next_record == 0x1c2de
        && result.remaining_counter == 10 && result.dispatch_target == 0x3948a
        && result.cursor == 0x25800 && read(next, 0x1f974, 4) == result.cursor
        && read(next, 0x1f978, 4) == 0x256c0 && read(next, 0x1f98c, 1) == 0
        && read(next, 0x1f96c, 4) == 0x1f964 && read(next, 0x1f970, 4) == 0x1f8ec
        && !result.original_execution_observed && memory.checksum() == checksum);
    test_deuteros_amiga_news_post_planar_terminator(result, clear, graphics, next);
}
