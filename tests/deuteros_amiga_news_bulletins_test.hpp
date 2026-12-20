#pragma once

#include "engine/deuteros_amiga_news_bulletins_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_news_bulletins_hover(
    const eon::DeuterosAmigaHoverHighlightEonCheckpoint& highlight,
    const eon::DeuterosAmigaTitleHitSelectionOutcome& selection,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = highlight;
    detached.eon_applied = false;
    assert(!advance_deuteros_amiga_news_bulletins_hover(detached, selection, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto table = damaged.read_linear_range(0x1c4c0, 2);
    assert(table);
    const auto stream = ((*table)[0] == 0x04 && (*table)[1] == 0xa3) ? 0x1c925U : 0x1c8f2U;
    const auto text = damaged.read_linear_range(stream, 1);
    assert(text);
    assert(damaged.apply({"test-news-bulletins-damaged-text", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, stream}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*text)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_hover(highlight, selection, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_hover(highlight, selection, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins hover: " + result.error);
    assert(((result.checkpoint.source_offset == 0x16123 && result.checkpoint.source_size == 20
            && result.checkpoint.text_key == "deuteros.amiga.title.news-bulletins")
        || (result.checkpoint.source_offset == 0x778f2 && result.checkpoint.source_size == 14
            && result.checkpoint.text_key == "deuteros.amiga.title.news-bulletins-english"))
        && result.checkpoint.cursor_after == highlight.cursor + result.checkpoint.source_size && memory.checksum() == checksum);
}

inline void test_deuteros_amiga_news_bulletins_action(
    const eon::DeuterosAmigaTitleHitSelectionOutcome& selection,
    const eon::DeuterosAmigaTitlePreDispatchOutcome& dispatch, const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = dispatch;
    detached.action_target = 0;
    assert(!advance_deuteros_amiga_news_bulletins_action(selection, detached, private_memory).accepted
        && private_memory.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_action(selection, dispatch, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins action: " + result.error);
    const auto cleared = private_memory.read_linear_range(0x1c13c, 40);
    assert(result.eon_applied && !result.original_execution_observed && result.stop_before_address == 0x41a68
        && cleared && std::all_of(cleared->begin(), cleared->end(), [](auto byte) { return byte == 0; })
        && memory.checksum() == checksum);
}
