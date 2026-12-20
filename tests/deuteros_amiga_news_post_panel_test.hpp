#pragma once

#include "engine/deuteros_amiga_news_post_panel_eon.hpp"

#include <cassert>

// Called with the selected-copy report source, after its materialization.
inline void test_deuteros_amiga_news_post_panel(
    const eon::DeuterosAmigaNewsBulletinsReportSourceEonResult& source,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto detached = source;
    detached.eon_materialized = false;
    assert(!advance_deuteros_amiga_news_post_panel(detached, graphics, memory).accepted);
    auto wrong_stream = source;
    wrong_stream.stream_address ^= 2U;
    assert(!advance_deuteros_amiga_news_post_panel(wrong_stream, graphics, memory).accepted);
    const auto result = advance_deuteros_amiga_news_post_panel(source, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News post-panel: " + result.error);
    assert(result.generation == graphics.generation && result.selection_sequence == source.selection_sequence
        && result.stream_address == source.stream_address && result.stream_index == 0x190
        && result.stop_before_address == 0x1fbde && !result.original_execution_observed
        && memory.checksum() == checksum);
}
