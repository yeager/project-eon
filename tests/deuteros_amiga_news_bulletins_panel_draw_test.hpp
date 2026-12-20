#pragma once

#include "engine/deuteros_amiga_news_bulletins_panel_draw_eon.hpp"
#include "deuteros_amiga_news_bulletins_report_source_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_panel_draw(
    const eon::DeuterosAmigaNewsBulletinsPanelUpdateEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory,
    const eon::DeuterosAmigaNewsReportCopyEonEvidence& copy) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = previous;
    detached.stop_before_address = 0;
    assert(!advance_deuteros_amiga_news_bulletins_panel_draw(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_panel_draw(previous, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins panel draw: " + result.error);
    assert(result.stop_before_address == 0x3966c && result.border_bytes == 1024
        && result.fill_bytes == 12288 && read(private_memory, 0x1f970, 4) == 0x1f904
        && memory.checksum() == checksum);
    for (std::uint32_t y = 53; y < 181; ++y)
        for (std::uint32_t x = 0; x < 32; ++x)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                if (y >= 57 && y < 153) {
                    assert(read(private_memory, graphics.display_base + y * 0x28U + 7U + x + plane * 0x1f40U, 1)
                        == read(memory, 0x2dbe0U + plane, 1));
                } else if ((y < 85 || y >= 149) && x < 4) {
                    assert(read(private_memory, graphics.display_base + y * 0x28U + 7U + x + plane * 0x1f40U, 1)
                        == read(memory, 0x2d5c2U + x * 4U + plane, 1));
                }
            }
    test_deuteros_amiga_news_bulletins_report_source(result, copy, graphics, private_memory);
}
