#pragma once

#include "engine/deuteros_amiga_news_bulletins_report_render_eon.hpp"
#include "deuteros_amiga_news_post_panel_test.hpp"
#include "deuteros_amiga_news_post_report_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_report_source(
    const eon::DeuterosAmigaNewsBulletinsPanelDrawEonResult& previous,
    const eon::DeuterosAmigaNewsReportCopyEonEvidence& copy,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = copy;
    detached.accepted = false;
    assert(!advance_deuteros_amiga_news_bulletins_report_source(previous, detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = copy;
    damaged.stream[0] ^= 0xffU;
    assert(!advance_deuteros_amiga_news_bulletins_report_source(previous, damaged, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_report_source(previous, copy, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News report source: " + result.error);
    const bool french = copy.selector == 2;
    assert(result.eon_materialized && !result.original_execution_observed
        && result.stream_address == (french ? 0x1e4adU : 0x1e567U)
        && result.source_offset == (french ? 0x15432U : 0x17d6cU)
        && result.stream_size == (french ? 20U : 15U)
        && result.text_key == (french ? "deuteros.amiga.news.report-french" : "deuteros.amiga.news.report-german"));
    const auto selected = private_memory.read_linear_range(result.stream_address, result.stream_size);
    assert(selected && std::equal(selected->begin(), selected->end(), copy.stream.begin()));
    assert(read(private_memory, 0x1c7a2, 2) == (french ? 0x202bU : 0x20e5U) && memory.checksum() == checksum);
    const auto after = private_memory.checksum();
    const auto repeated = advance_deuteros_amiga_news_bulletins_report_source(previous, copy, graphics, private_memory);
    assert(repeated.accepted && private_memory.checksum() == after);
    test_deuteros_amiga_news_post_panel(result, graphics, private_memory);
    const auto dispatch = advance_deuteros_amiga_news_post_panel(result, graphics, private_memory);
    if (!dispatch.accepted) throw std::runtime_error("Deuteros News report dispatch: " + dispatch.error);
    auto invalid = result;
    invalid.eon_materialized = false;
    assert(!advance_deuteros_amiga_news_bulletins_report_render(invalid, dispatch, graphics, private_memory).accepted
        && private_memory.checksum() == after);
    auto wrong_dispatch = dispatch;
    wrong_dispatch.stream_index = 0;
    assert(!advance_deuteros_amiga_news_bulletins_report_render(result, wrong_dispatch, graphics, private_memory).accepted
        && private_memory.checksum() == after);
    const auto rendered = advance_deuteros_amiga_news_bulletins_report_render(result, dispatch, graphics, private_memory);
    if (!rendered.accepted) throw std::runtime_error("Deuteros News report render: " + rendered.error);
    const auto cursor = graphics.display_base + 12U * 0xa0U + 17U;
    const auto length = french ? 12U : 7U;
    assert(rendered.checkpoint.eon_rendered && rendered.checkpoint.cursor == cursor
        && rendered.checkpoint.cursor_after == cursor + length && rendered.checkpoint.source_size == length
        && rendered.checkpoint.text_key == result.text_key);
    assert(rendered.background_width == length * 8U && rendered.background_height == 8
        && rendered.background_indices.size() == length * 64U);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t x = 0; x < rendered.background_width; ++x) {
            std::uint32_t index = 0;
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto old = read(memory, cursor + x / 8U + row * 0x28U + plane * 0x1f40U, 1);
                assert(old);
                index |= ((*old >> (7U - x % 8U)) & 1U) << plane;
            }
            assert(rendered.background_indices[row * rendered.background_width + x] == index);
        }
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto glyph = copy.stream[7U + column];
        assert(glyph >= 0x20 && glyph <= 0x7e);
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = read(memory, 0x1f46eU + (glyph - 0x20U) * 8U + row, 1);
                const auto old = read(memory, cursor + column + row * 0x28U + plane * 0x1f40U, 1);
                const auto fg = read(memory, 0x1f964U + plane * 2U + 1U, 1);
                assert(bits && old && fg);
                assert(read(private_memory, cursor + column + row * 0x28U + plane * 0x1f40U, 1)
                    == ((*old & (~*bits & 0xffU)) | (*fg & *bits)));
            }
    }
    test_deuteros_amiga_news_post_report(rendered, graphics, private_memory);
    assert(memory.checksum() == checksum);
}
