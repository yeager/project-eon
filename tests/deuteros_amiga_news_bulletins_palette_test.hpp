#pragma once

#include "engine/deuteros_amiga_news_bulletins_palette_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_palette(
    const eon::DeuterosAmigaNewsBulletinsPanelEonResult& panel,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = panel;
    detached.eon_applied = false;
    assert(!advance_deuteros_amiga_news_bulletins_palette(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = damaged.read_linear_range(0x41148, 1);
    assert(source);
    assert(damaged.apply({"test-news-bulletins-damaged-palette", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x41148}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*source)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_palette(panel, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_palette(panel, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins palette: " + result.error);
    assert(result.eon_load_rgb4 && !result.original_execution_observed && result.stop_before_address == 0x3964e
        && result.library_token == graphics.library_token && memory.checksum() == checksum);
    const auto first = memory.read_linear_range(0x1ed24, 10);
    const auto colors = memory.read_linear_range(0x41148, 6);
    const auto palette = private_memory.read_linear_range(0x1ed24, 16);
    assert(first && colors && palette);
    for (std::size_t i = 0; i < 10; ++i) assert((*palette)[i] == (*first)[i]);
    for (std::size_t i = 0; i < 6; ++i) assert((*palette)[10U + i] == (*colors)[i]);
}
