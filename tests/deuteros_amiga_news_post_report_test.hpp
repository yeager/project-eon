#pragma once

#include "engine/deuteros_amiga_news_post_report_eon.hpp"
#include "deuteros_amiga_news_post_planar_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_post_report(
    const eon::DeuterosAmigaNewsBulletinsReportRenderEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = previous;
    detached.checkpoint.stop_before_address = 0;
    assert(!advance_deuteros_amiga_news_post_report(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    const auto result = advance_deuteros_amiga_news_post_report(previous, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News post-report: " + result.error);
    assert(result.source == 0x66d52 && result.destination == graphics.display_base + 0x15U + 0xa0U * 0x28U
        && result.copied_bytes == 192 && result.stop_before_address == 0x39692
        && !result.original_execution_observed && read(private_memory, 0x3f78c, 2) == 3
        && read(private_memory, 0x3f760, 1) == 0 && read(private_memory, 0x3f7be, 2) == 15);
    for (std::uint32_t slot = 0; slot < 4; ++slot)
        assert(private_memory.read_linear_range(0x3f7c2U + slot * 14U, 14)
            == memory.read_linear_range(0x3f7fa, 14));
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                assert(read(private_memory, result.destination + row * 0x28U + column + plane * 0x1f40U, 1)
                    == read(memory, result.source + row * 0x70U + column * 4U + plane, 1));
    test_deuteros_amiga_news_post_planar(result, graphics, private_memory);
    assert(memory.checksum() == checksum);
}
