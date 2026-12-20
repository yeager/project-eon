#pragma once

#include "engine/deuteros_amiga_news_bulletins_panel_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_panel(
    const eon::DeuterosAmigaNewsBulletinsDrawEonResult& draw,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = draw;
    detached.eon_copied = false;
    assert(!advance_deuteros_amiga_news_bulletins_panel(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = damaged.read_linear_range(0x2d688, 1);
    assert(source);
    assert(damaged.apply({"test-news-bulletins-damaged-panel", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2d688}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*source)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_panel(draw, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_panel(draw, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins panel: " + result.error);
    assert(result.eon_applied && !result.original_execution_observed && result.stop_before_address == 0x39646
        && result.destination == graphics.display_base + 646 && result.byte_count == 34U * 168U * 4U
        && memory.checksum() == checksum);
    const auto mode = private_memory.read_linear_range(0x1be86, 1);
    assert(mode && (*mode)[0] == 9);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t y = 0; y < 168; ++y)
            for (std::uint32_t x = 0; x < 34; ++x) {
                const auto pixel = private_memory.read_linear_range(
                    result.destination + plane * 0x1f40U + y * 0x28U + x, 1);
                assert(pixel && (*pixel)[0] == 0);
            }
}
