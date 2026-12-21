#pragma once

#include "engine/deuteros_amiga_research_special_panel_eon.hpp"

namespace eon {

struct DeuterosResearchSpecialPaletteEon {
    bool accepted = false, eon_load_rgb4 = false, original_execution_observed = false;
    bool display_pending = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t project = 0, message = 0, library_token = 0, stop_before_address = 0;
    std::array<std::uint16_t, 8> rgb4{};
};

// $37dcc selects index 18 in $41170. The bounded LoadRGB4 policy
// replaces only the last three shadow words and preserves the first five.
[[nodiscard]] inline DeuterosResearchSpecialPaletteEon
advance_deuteros_research_special_palette(
    const DeuterosResearchSpecialPanelEon& panel,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchSpecialPaletteEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!panel.accepted || panel.original_execution_observed || panel.stop_before_address != 0x37dcc
        || (panel.project != 13 && panel.project != 25)
        || panel.message != (panel.project == 13 ? 7U : 3U) || panel.display_pending != (panel.project == 25)
        || read(memory, 0x1c168, 2) != panel.message || read(memory, 0x1be86, 1) != 9
        || !graphics.generation || !graphics.library_token || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x37dcc, 0x1e, "6a7f37956447ad7cf41804ea2f4eb47a8311682eee9f1ab471a810136d515501")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || !matches(memory, 0x4116c, 1, "4bf5122f344554c53bde2ebb8cd2b7e3d1600ad631c385a5d7cce23c7785459a")
        || !matches(memory, 0x41148, 6, "801e455141015ea76c2961145e02fdd9e23ab2ed6c204e16371e10b382340fa8"))
        return reject("Deuteros special Research palette lacks its owned caller, library or source");
    const auto colors = memory.read_linear_range(0x41148, 6);
    if (!colors) return reject("Deuteros special Research palette source is unowned");
    auto next = memory;
    const auto applied = next.apply({"deuteros-research-special-palette-" + std::to_string(graphics.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8}, Width::byte,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed2e}, Width::longword,
            NativeRuntimeByteOrder::big_endian,
            (std::uint32_t{(*colors)[0]} << 24U) | (std::uint32_t{(*colors)[1]} << 16U)
                | (std::uint32_t{(*colors)[2]} << 8U) | (*colors)[3]},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed32}, Width::word,
            NativeRuntimeByteOrder::big_endian, (std::uint32_t{(*colors)[4]} << 8U) | (*colors)[5]}}});
    if (!applied.accepted) return reject(applied.error);
    const auto palette = next.read_linear_range(0x1ed24, 16);
    if (!palette) return reject("Deuteros special Research RGB4 destination is unowned");
    for (std::size_t i = 0; i < result.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*palette)[i * 2U]} << 8U)
            | (*palette)[i * 2U + 1U]);
        if (color & 0xf000U) return reject("Deuteros special Research palette contains a non-RGB4 word");
        result.rgb4[i] = color;
    }
    result.generation = graphics.generation; result.library_token = graphics.library_token;
    result.project = panel.project; result.message = panel.message; result.display_pending = panel.display_pending;
    result.stop_before_address = 0x37dd4;
    result.eon_load_rgb4 = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
