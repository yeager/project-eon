#pragma once

#include "engine/deuteros_amiga_training_entry_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

#include <array>

namespace eon {

struct DeuterosAmigaTrainingPaletteEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t library_token = 0, stop_before_address = 0;
    std::array<std::uint16_t, 8> rgb4{};
    bool eon_load_rgb4 = false, original_execution_observed = false;
};

// $24226 calls the same bounded LoadRGB4 subset as the News palette.
// The caller resumes at $2422c; the next drawing service is separate.
[[nodiscard]] inline DeuterosAmigaTrainingPaletteEonResult
advance_deuteros_amiga_training_palette(const DeuterosAmigaTrainingEntryEonResult& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingPaletteEonResult result;
    if (!entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !entry.generation || entry.generation != graphics.generation || !entry.selection_sequence
        || entry.stop_before_address != 0x24226 || entry.palette_index != 0 || !graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x2421a, 0x0e, "d4d93cd149d44f30c909a908d2e2e81efca7e379fc4379865d77daddecc5e561")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || !matches(memory, 0x410dc, 6, "801e455141015ea76c2961145e02fdd9e23ab2ed6c204e16371e10b382340fa8")
        || !matches(memory, 0x4115a, 1, "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")) {
        result.error = "Deuteros Training palette lacks its owned caller or library source";
        return result;
    }
    const auto colors = memory.read_linear_range(0x410dc, 6);
    if (!colors) { result.error = "Deuteros Training palette source is unowned"; return result; }
    auto next = memory;
    const auto applied = next.apply({"deuteros-training-palette-" + std::to_string(entry.generation)
        + "-" + std::to_string(entry.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed2e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            (std::uint32_t{(*colors)[0]} << 24U) | (std::uint32_t{(*colors)[1]} << 16U)
                | (std::uint32_t{(*colors)[2]} << 8U) | (*colors)[3]},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed32},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            (std::uint32_t{(*colors)[4]} << 8U) | (*colors)[5]}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    const auto palette = next.read_linear_range(0x1ed24, 16);
    if (!palette) { result.error = "Deuteros Training palette destination is unowned"; return result; }
    for (std::size_t i = 0; i < result.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*palette)[i * 2U]} << 8U)
            | (*palette)[i * 2U + 1U]);
        if (color & 0xf000U) { result.error = "Deuteros Training palette is not RGB4"; return result; }
        result.rgb4[i] = color;
    }
    result.generation = entry.generation;
    result.selection_sequence = entry.selection_sequence;
    result.library_token = graphics.library_token;
    result.stop_before_address = 0x2422c;
    result.eon_load_rgb4 = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
