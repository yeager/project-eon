#pragma once

#include "engine/deuteros_amiga_news_bulletins_selector_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_selector(
    const eon::DeuterosAmigaNewsBulletinsPaletteEonResult& palette,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = palette;
    detached.eon_load_rgb4 = false;
    assert(!advance_deuteros_amiga_news_bulletins_selector(detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = read(damaged, 0x20bf2, 1);
    assert(source);
    assert(damaged.apply({"test-news-selector-code", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20bf2}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *source ^ 0xffU}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_selector(palette, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_news_bulletins_selector(palette, graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros News Bulletins selector: " + result.error);
    assert(result.selector.eon_selected && !result.selector.original_execution_observed
        && result.selector.pointer_address == 0x21522 && result.selector.word_address == 0x1305c
        && result.selector.saved_word == 0 && result.selector.descriptor == 0xbd
        && result.selector.d0_word == 0x5c && result.selector.stop_before_address == 0x20c26);
    assert(read(private_memory, 0x13122, 4) == 0x1305c && read(private_memory, 0x222ae, 4) == 0x21522
        && read(private_memory, 0x417a2, 2) == 0xbd && read(private_memory, 0x3939e, 1) == 1
        && read(private_memory, 0x1305c, 2) == read(memory, 0x1305c, 2)
        && memory.checksum() == checksum);
    const auto after = private_memory.checksum();
    assert(!advance_deuteros_amiga_news_bulletins_selector(palette, graphics, private_memory).accepted
        && private_memory.checksum() == after);
}
