#pragma once

#include "engine/deuteros_amiga_news_post_planar_eon.hpp"
#include "deuteros_amiga_news_post_planar_loop_test.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_news_post_planar(
    const eon::DeuterosAmigaNewsPostReportEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto next = memory;
    auto detached = previous;
    detached.stop_before_address = 0;
    assert(!advance_deuteros_amiga_news_post_planar(detached, graphics, next).accepted
        && next.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_post_planar(previous, graphics, next);
    if (!result.accepted) throw std::runtime_error("Deuteros News post-planar: " + result.error);
    assert(result.stop_before_address == 0x396ca && result.cleared_address == 0x256c0
        && result.cleared_bytes == 0x7d00 && !result.original_execution_observed
        && read(next, 0x222b2, 4) == 0x2214c && read(next, 0x22d34, 2) == 13
        && read(next, 0x222a2, 4) == 0 && read(next, 0x3940a, 2) == 0
        && read(next, 0x1f98e, 1) == 1 && read(next, 0x1f994, 4) == 0x28
        && read(next, 0x1f998, 4) == 0x1f40);
    const auto cleared = next.read_linear_range(0x256c0, 0x7d00);
    assert(cleared && std::all_of(cleared->begin(), cleared->end(), [](auto byte) { return byte == 0; }));
    test_deuteros_amiga_news_post_planar_loop(result, result, graphics, next);
    assert(memory.checksum() == checksum);
}
