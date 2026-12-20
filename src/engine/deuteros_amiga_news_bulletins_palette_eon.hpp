#pragma once

#include "engine/deuteros_amiga_news_bulletins_panel_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsPaletteEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t library_token = 0, viewport = 0x12e12, stop_before_address = 0;
    std::array<std::uint16_t, 8> rgb4{};
    bool eon_load_rgb4 = false, original_execution_observed = false;
};

// $39646 selects palette 18. $41170 replaces the last three of the
// eight RGB4 words and calls the owned graphics-library subset.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsPaletteEonResult
advance_deuteros_amiga_news_bulletins_palette(
    const DeuterosAmigaNewsBulletinsPanelEonResult& panel,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsPaletteEonResult result;
    if (!panel.accepted || !panel.eon_applied || panel.original_execution_observed
        || !panel.selection_sequence || panel.stop_before_address != 0x39646
        || read(memory, 0x1be86, 1) != 9 || !graphics.generation || !graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x39646, 8, "9a8e958b5fa13d1bab67ec71712fc72eb65a6c23214cbaaad2a22491af66a2f4")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || !matches(memory, 0x4116c, 1, "4bf5122f344554c53bde2ebb8cd2b7e3d1600ad631c385a5d7cce23c7785459a")
        || !matches(memory, 0x41148, 6, "801e455141015ea76c2961145e02fdd9e23ab2ed6c204e16371e10b382340fa8")) {
        result.error = "Deuteros News Bulletins palette lacks its owned caller, library or source";
        return result;
    }
    const auto colors = memory.read_linear_range(0x41148, 6);
    if (!colors) { result.error = "Deuteros News Bulletins palette source is unowned"; return result; }
    auto next = memory;
    const auto applied = next.apply({"deuteros-news-bulletins-palette-"
        + std::to_string(graphics.generation) + "-" + std::to_string(panel.selection_sequence)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed2e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            (std::uint32_t{(*colors)[0]} << 24U) | (std::uint32_t{(*colors)[1]} << 16U)
                | (std::uint32_t{(*colors)[2]} << 8U) | (*colors)[3]},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed32},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            (std::uint32_t{(*colors)[4]} << 8U) | (*colors)[5]}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    const auto palette = next.read_linear_range(0x1ed24, 16);
    if (!palette) { result.error = "Deuteros News Bulletins RGB4 destination is unowned"; return result; }
    for (std::size_t i = 0; i < result.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*palette)[i * 2U]} << 8U)
            | (*palette)[i * 2U + 1U]);
        if (color & 0xf000U) {
            result.error = "Deuteros News Bulletins palette contains a non-RGB4 word"; return result;
        }
        result.rgb4[i] = color;
    }
    result.selection_sequence = panel.selection_sequence;
    result.library_token = graphics.library_token;
    result.stop_before_address = 0x3964e;
    result.eon_load_rgb4 = true;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
