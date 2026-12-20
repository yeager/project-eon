#pragma once

#include "engine/deuteros_amiga_research_entry_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaResearchPaletteEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t library_token = 0, stop_before_address = 0;
    std::array<std::uint16_t, 8> rgb4{};
    bool eon_load_rgb4 = false, original_execution_observed = false;
};

// $255ca calls $25240, whose first operation selects palette 1. The
// subsequent $41bb4 call is a separate graphics stream boundary.
[[nodiscard]] inline DeuterosAmigaResearchPaletteEon
advance_deuteros_amiga_research_palette_eon(const DeuterosAmigaResearchEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchPaletteEon result;
    if (!entry.accepted || entry.original_execution_observed || !entry.generation
        || entry.generation != graphics.generation || !entry.selection_sequence
        || entry.stop_before_address != 0x255ca || !graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x255ca, 4, "f7b82347a04f1d69d70fe96fa8da39a5bb48e9024fb8be006cef13c42fd4cf9e")
        || !matches(memory, 0x25240, 30, "548c86df51d8cad05d60e370f8c3b1cbc1b09243dccba7c673ba6ea10a32780d")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || read(memory, 0x4115a, 1) != 0 || !matches(memory, 0x410e2, 6,
            "b951014113f7892e729e8fc6e610f56bbb04ccafc85003c108fdc01d6d83dd88")) {
        result.error = "Deuteros Research palette lacks its owned caller, library or source";
        return result;
    }
    const auto colors = memory.read_linear_range(0x410e2, 6);
    if (!colors) { result.error = "Deuteros Research palette source is unowned"; return result; }
    auto next = memory;
    const auto applied = next.apply({"deuteros-research-palette-" + std::to_string(entry.generation)
        + "-" + std::to_string(entry.host_event_count), true, {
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
    if (!palette) { result.error = "Deuteros Research palette destination is unowned"; return result; }
    for (std::size_t i = 0; i < result.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*palette)[i * 2U]} << 8U)
            | (*palette)[i * 2U + 1U]);
        if (color & 0xf000U) { result.error = "Deuteros Research palette is not RGB4"; return result; }
        result.rgb4[i] = color;
    }
    result.generation = entry.generation;
    result.selection_sequence = entry.selection_sequence;
    result.library_token = graphics.library_token;
    result.stop_before_address = 0x2524e;
    result.eon_load_rgb4 = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
