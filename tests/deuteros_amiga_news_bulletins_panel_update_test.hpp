#pragma once

#include "engine/deuteros_amiga_news_bulletins_panel_update_eon.hpp"
#include "deuteros_amiga_news_bulletins_panel_draw_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_panel_update(
    const eon::DeuterosAmigaNewsBulletinsReturnEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory,
    const eon::DeuterosAmigaNewsReportCopyEonEvidence& copy) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = previous;
    detached.stop_before_address = 0;
    assert(!advance_deuteros_amiga_news_bulletins_panel_update(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    const auto word = read(memory, 0x202bc, 2);
    assert(word);
    // $20cba receives both a clear word and a previously selected panel
    // word in source-backed paths. Exercise each on private media-backed state.
    for (const std::uint32_t branch_word : {0U, 6U}) {
        auto branch = memory;
        assert(branch.apply({"test-news-panel-word", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, branch_word}}}).accepted);
        const auto branch_result = advance_deuteros_amiga_news_bulletins_panel_update(previous, graphics, branch);
        if (!branch_result.accepted)
            throw std::runtime_error("Deuteros News Bulletins panel branch: " + branch_result.error);
        assert(branch_result.prior_word == branch_word && branch_result.copied_bytes == (branch_word ? 192U : 0U)
            && read(branch, 0x202bc, 2) == 6);
    }
    const auto result = advance_deuteros_amiga_news_bulletins_panel_update(previous, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins panel update: " + result.error);
    assert(result.prior_word == *word && result.next_word == 6 && result.stop_before_address == 0x39664
        && result.copied_bytes == (*word ? 192U : 0U) && read(private_memory, 0x202bc, 2) == 6
        && !result.original_execution_observed && memory.checksum() == checksum);
    if (*word)
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    assert(read(private_memory, result.destination + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read(memory, result.source + row * 0x70U + column * 4U + plane, 1));
    test_deuteros_amiga_news_bulletins_panel_draw(result, graphics, private_memory, copy);
}
