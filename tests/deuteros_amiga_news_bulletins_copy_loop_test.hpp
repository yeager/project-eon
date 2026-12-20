#pragma once

#include "engine/deuteros_amiga_news_bulletins_copy_loop_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_copy_loop(
    const eon::DeuterosAmigaNewsBulletinsSelectorEonResult& selector,
    const eon::DeuterosAmigaPostPlanarDescriptorEonCheckpoint& descriptor,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = selector;
    detached.selector.saved_word = 1;
    assert(!advance_deuteros_amiga_news_bulletins_copy_loop(detached, descriptor, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = read(damaged, 0x641fe, 1);
    assert(source);
    assert(damaged.apply({"test-news-copy-loop-source", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x641fe}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *source ^ 0xffU}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_copy_loop(selector, descriptor, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_copy_loop(selector, descriptor, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins copy loop: " + result.error);
    assert(result.checkpoint.eon_completed && !result.checkpoint.original_execution_observed
        && result.checkpoint.helper_calls == 10 && result.checkpoint.copied_bytes == 1920
        && result.checkpoint.saved_word == 0 && result.checkpoint.stop_before_address == 0x20c58);
    for (std::uint32_t iteration = 0; iteration < 12; ++iteration) {
        const auto d6 = 11U - iteration;
        if (d6 == 4 || d6 == 5) continue;
        const auto pair = read(memory, 0x20a3cU + iteration * 4U + 2U, 2);
        assert(pair);
        const auto offset = (*pair >> 8U) + (*pair & 0xffU) * 0x28U;
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    assert(read(private_memory, graphics.display_base + offset + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read(memory, 0x641feU + row * 0x40U + column * 4U + plane, 1));
    }
    assert(memory.checksum() == checksum);
}
