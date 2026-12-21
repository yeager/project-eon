#pragma once

#include "engine/deuteros_amiga_production_entry_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include <array>

namespace eon {

struct DeuterosAmigaProductionDeselectEon;

struct DeuterosAmigaProductionPaletteEonResult {
    bool accepted = false, eon_load_rgb4 = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t library_token = 0, stop_before_address = 0;
    std::array<std::uint16_t, 8> rgb4{};
};

// $24c60 selects palette 1. Model only the owned $41170 LoadRGB4
// subset, stopping before the first $41bb4 view operation.
template<class Call>
    requires (std::is_same_v<Call, DeuterosAmigaProductionEntryPrefixEon>
        || std::is_same_v<Call, DeuterosAmigaProductionDeselectEon>)
[[nodiscard]] inline DeuterosAmigaProductionPaletteEonResult
advance_deuteros_amiga_production_palette(const Call& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionPaletteEonResult result;
    const bool owned_call = [&] {
        if constexpr (std::is_same_v<Call, DeuterosAmigaProductionDeselectEon>) {
            return (entry.transferred_team == 1 || entry.transferred_team == 2) && entry.stop_before_address == 0x24c60
                && entry.bay_slot >= 0x19e0a && entry.bay_slot < 0x19e12
                && !(entry.bay_slot & 1U) && read(memory, entry.bay_slot, 2) == entry.transferred_team
                && read(memory, 0x19dc6, 2) == 0
                && matches(memory, 0x250c4, 6, "30789d503ba5ede6cdb0653624465264c703b1b03619f1559df82328bf85a5d0");
        } else {
            return entry.stop_before_address == 0x25130
                && matches(memory, 0x25130, 10, "b8da066dfc3bad63d04a99e389a196cb721bda2b26a83252ea13a1e761cbf27b");
        }
    }();
    if (!entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !entry.generation || entry.generation != graphics.generation || !entry.selection_sequence
        || !entry.host_event_count || !owned_call || !graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x24c60, 0x1e, "6a383a8022bce81bf4fcc1bc6c3cc2d422567ab99e626611e4e1396471279f10")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || !matches(memory, 0x410e2, 6, "b951014113f7892e729e8fc6e610f56bbb04ccafc85003c108fdc01d6d83dd88")
        || !matches(memory, 0x4115b, 1, "4bf5122f344554c53bde2ebb8cd2b7e3d1600ad631c385a5d7cce23c7785459a")) {
        result.error = "Deuteros Production palette lacks its owned caller, library or source";
        return result;
    }
    const auto colors = memory.read_linear_range(0x410e2, 6);
    if (!colors) { result.error = "Deuteros Production palette source is unowned"; return result; }
    auto next = memory;
    const auto applied = next.apply({"deuteros-production-palette-" + std::to_string(entry.generation)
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
    if (!palette) { result.error = "Deuteros Production palette destination is unowned"; return result; }
    for (std::size_t i = 0; i < result.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*palette)[i * 2U]} << 8U)
            | (*palette)[i * 2U + 1U]);
        if (color & 0xf000U) { result.error = "Deuteros Production palette is not RGB4"; return result; }
        result.rgb4[i] = color;
    }
    result.generation = entry.generation;
    result.selection_sequence = entry.selection_sequence;
    result.host_event_count = entry.host_event_count;
    result.library_token = graphics.library_token;
    result.stop_before_address = 0x24c6a;
    result.eon_load_rgb4 = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
