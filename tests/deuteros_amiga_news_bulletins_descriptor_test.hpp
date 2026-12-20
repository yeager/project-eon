#pragma once

#include "engine/deuteros_amiga_news_bulletins_descriptor_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_descriptor(
    const eon::DeuterosAmigaNewsBulletinsSelectorEonResult& selector,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = selector;
    detached.selector.descriptor = 0xb0;
    assert(!decode_deuteros_amiga_news_bulletins_descriptor(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = read(damaged, 0x76e24, 1);
    assert(source);
    assert(damaged.apply({"test-news-descriptor-code", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x76e24}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *source ^ 0xffU}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!decode_deuteros_amiga_news_bulletins_descriptor(selector, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = decode_deuteros_amiga_news_bulletins_descriptor(selector, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins descriptor: " + result.error);
    assert(result.checkpoint.eon_decoded && !result.checkpoint.original_execution_observed
        && result.checkpoint.source == 0x76e24 && result.checkpoint.source_cursor == 0x76e2a
        && result.checkpoint.destination == graphics.display_base + 0x1cc0
        && result.checkpoint.output_bytes == 384 && result.checkpoint.width == 12 && result.checkpoint.height == 16);
    assert((result.checkpoint.packet_families == std::array<std::uint32_t, 4>{0, 0, 1, 0}));
    assert(read(private_memory, 0x410c8, 2) == 12 && read(private_memory, 0x410ca, 2) == 0x8010
        && read(private_memory, 0x410cc, 2) == 3 && read(private_memory, 0x410ce, 2) == 16);
    const auto pair = memory.read_linear_range(0x76e2a, 2);
    assert(pair);
    for (std::uint32_t word = 0; word < 192; ++word) {
        const auto address = graphics.display_base + 0x1cc0U + (word / 12U) * 0x28U
            + ((word / 4U) % 3U) * 2U + (word % 4U) * 0x1f40U;
        const auto actual = private_memory.read_linear_range(address, 2);
        assert(actual && (*actual)[0] == (*pair)[1] && (*actual)[1] == (*pair)[0]);
    }
    assert(memory.checksum() == checksum);
}
