#pragma once

#include "engine/deuteros_amiga_news_bulletins_draw_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_draw(
    const eon::DeuterosAmigaNewsBulletinsActionEonResult& action,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = action;
    detached.eon_applied = false;
    assert(!advance_deuteros_amiga_news_bulletins_draw(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = damaged.read_linear_range(0x66da6, 1);
    assert(source);
    assert(damaged.apply({"test-news-bulletins-damaged-image", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x66da6}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*source)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_draw(action, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_draw(action, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins draw: " + result.error);
    assert(result.eon_copied && !result.original_execution_observed && result.source == 0x66da6
        && result.destination == graphics.display_base + 0x783 && result.copied_bytes == 192
        && result.stop_before_address == 0x39638 && memory.checksum() == checksum);
    for (std::uint32_t y = 0; y < 16; ++y)
        for (std::uint32_t x = 0; x < 3; ++x)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto from = memory.read_linear_range(result.source + y * 0x70U + x * 4U + plane, 1);
                const auto to = private_memory.read_linear_range(result.destination + y * 0x28U + x + plane * 0x1f40U, 1);
                assert(from && to && (*from)[0] == (*to)[0]);
            }
}
