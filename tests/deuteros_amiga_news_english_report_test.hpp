#pragma once

#include "engine/deuteros_amiga_news_english_report_eon.hpp"
#include "engine/deuteros_amiga_news_post_panel_eon.hpp"

#include <cassert>

// Detached source-bound fixture. Selector 1 has no language copy. The
// original bytes below are borrowed from the admitted Disk 1 image.
inline void test_deuteros_amiga_news_english_report(const eon::AmigaAdf& disk) {
    using namespace eon;
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)))
        == "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-english-news-source", true, {}};
    const auto copy = [&seed](std::uint32_t address, std::span<const std::uint8_t> bytes) {
        for (std::size_t i = 0; i < bytes.size(); ++i)
            seed.effects.push_back({seed.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, bytes[i]});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 5>{{
        {0x1c7a2, 2}, {0x1e321, 20}, {0x3966c, 0x12}, {0x1fbce, 0x18}, {0x1f9f6, 0x50}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        copy(address, bytes);
    }
    constexpr std::array<std::uint8_t, 4> table_pointer{0, 1, 0xc4, 0x82};
    constexpr std::array<std::uint8_t, 1> mode{9};
    copy(0x1f97c, table_pointer);
    copy(0x1be86, mode);
    assert(memory.apply(seed).accepted);
    DeuterosAmigaTrackdiskEonCheckpoint load;
    load.generation = 1;
    load.title_load_media_staged_by_eon = true;
    load.title_load_selector_eon_read = true;
    load.title_load_selector_value = 1;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    DeuterosAmigaNewsBulletinsPanelDrawEonResult panel;
    panel.accepted = true;
    panel.selection_sequence = 1;
    panel.stop_before_address = 0x3966c;
    const auto checksum = memory.checksum();
    const auto source = advance_deuteros_amiga_english_news_report_source(panel, load, graphics, memory);
    assert(source.accepted && source.eon_existing_source && !source.eon_materialized
        && source.source_offset == 0x79328 && source.stream_address == 0x1e321
        && source.stream_size == 20 && source.text_key == "deuteros.amiga.news.report-english");
    const auto dispatch = advance_deuteros_amiga_news_post_panel(source, graphics, memory);
    assert(dispatch.accepted && dispatch.stream_index == 0x190 && dispatch.stream_address == 0x1e321);
    auto invalid = load;
    invalid.title_load_selector_value = 3;
    assert(!advance_deuteros_amiga_english_news_report_source(panel, invalid, graphics, memory).accepted);
    auto damaged = memory;
    assert(damaged.apply({"test-deuteros-english-news-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1e328},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_english_news_report_source(panel, load, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    assert(memory.checksum() == checksum);
}
