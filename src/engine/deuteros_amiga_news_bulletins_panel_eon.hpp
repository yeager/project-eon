#pragma once

#include "engine/deuteros_amiga_news_bulletins_draw_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsPanelEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t destination = 0, byte_count = 0, stop_before_address = 0;
    bool eon_applied = false, original_execution_observed = false;
};

// $39638 calls $2daa4 with index five. Its source row has no optional
// subcalls, so $2db1a fills the bounded rectangle from the four plane bytes.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsPanelEonResult
advance_deuteros_amiga_news_bulletins_panel(
    const DeuterosAmigaNewsBulletinsDrawEonResult& draw,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsPanelEonResult result;
    if (!draw.accepted || !draw.eon_copied || draw.original_execution_observed || !draw.selection_sequence
        || draw.stop_before_address != 0x39638 || draw.source != 0x66da6 || draw.copied_bytes != 192
        || draw.destination != graphics.display_base + 0x783U || !graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x39638, 0x10, "978a244291350cddd6b96b8fc4d02369cf674fff0ce9a9b40245bc71327c1d5d")
        || !matches(memory, 0x2daa4, 0x9c, "fad698a1b7931315d7b0adefd35c7c3884860fe4746a80fc4166b0d50791a1ed")
        || !matches(memory, 0x2d688, 12, "b3d50eaf8bd12ed6fecf5b03a57afeeca55eec1f63cfe53076a32f6c327ee68f")
        || !matches(memory, 0x2dbd4, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
        || !matches(memory, 0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")) {
        result.error = "Deuteros News Bulletins panel lacks its owned draw, source or display";
        return result;
    }
    for (std::uint32_t y = 0; y < 16; ++y)
        for (std::uint32_t x = 0; x < 3; ++x)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto source = memory.read_linear_range(draw.source + y * 0x70U + x * 4U + plane, 1);
                const auto dest = memory.read_linear_range(draw.destination + y * 0x28U + x + plane * 0x1f40U, 1);
                if (!source || !dest || (*source)[0] != (*dest)[0]) {
                    result.error = "Deuteros News Bulletins preceding image changed";
                    return result;
                }
            }
    const auto planes = memory.read_linear_range(0x2dbd4, 4);
    if (!planes) { result.error = "Deuteros News Bulletins fill source is unowned"; return result; }
    constexpr std::uint32_t destination_offset = 16U * 0x28U + 6U;
    constexpr std::uint32_t width = 0x22, height = 0xa8;
    if (destination_offset + (height - 1U) * 0x28U + width > 0x1f40U) {
        result.error = "Deuteros News Bulletins fill exceeds the display";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-panel-"
        + std::to_string(graphics.generation) + "-" + std::to_string(draw.selection_sequence)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1be86, MemoryTransferElementWidth::byte, 9);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t y = 0; y < height; ++y)
            for (std::uint32_t x = 0; x < width; ++x) {
                const auto address = graphics.display_base + destination_offset + y * 0x28U + x + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News Bulletins fill destination is unowned"; return result;
                }
                add(address, MemoryTransferElementWidth::byte, (*planes)[plane]);
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.selection_sequence = draw.selection_sequence;
    result.destination = graphics.display_base + destination_offset;
    result.byte_count = width * height * 4U;
    result.stop_before_address = 0x39646;
    result.eon_applied = true; result.accepted = true;
    return result;
}

} // namespace eon
