#pragma once

#include "engine/deuteros_amiga_bootstrap_lifecycle.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaBootBitmapBridgeEonResult {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint32_t plane_base = 0;
    bool original_execution_observed = false;
};

// Reconstruct only the boot bitmap header in a separate Eon environment.
// The virtual Exec/task/device/stack addresses and memory budget are policy
// inputs, not captured machine state. The graphics capability must be the one
// issued by the live Eon graphics service. No live memory is mutated here.
[[nodiscard]] inline DeuterosAmigaBootBitmapBridgeEonResult
prepare_deuteros_amiga_boot_bitmap_bridge_eon(
    std::span<const std::uint8_t> boot_image,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& live) {
    DeuterosAmigaBootBitmapBridgeEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!graphics.generation || !graphics.library_token
        || graphics.provenance != DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset)
        return reject("Deuteros boot bitmap bridge lacks an Eon graphics capability");
    // Explicit virtual resources for the isolated lifecycle. The chip budget
    // selects $8ab00; this does not assert an original machine's free memory.
    const DeuterosAmigaBootstrapExecResources resources{
        graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
        graphics.library_token, 0x10000, 0x80000};
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(boot_image, resources);
    if (!boot || boot->advance() != 0x12910 || boot->open_boot_trackdisk() != 0x1291c
        || boot->finish_boot_open() != 0x12a6a || boot->begin_display_dispatch() != 0x1300c
        || boot->open_boot_graphics() != 0x13028 || boot->query_boot_memory() != 0x13058)
        return reject("Deuteros boot bitmap bridge cannot establish the boot lifecycle");
    const auto before = boot->memory().read_linear_range(0x12e3a, 24);
    const auto bitmap = boot->initialize_boot_bitmap();
    const auto after = boot->memory().read_linear_range(0x12e3a, 24);
    if (!before || !bitmap || !bitmap->accepted || !after || bitmap->plane_base != 0x8ab00)
        return reject("Deuteros boot bitmap bridge cannot establish the bitmap header");
    NativeRuntimeEffectBatch effects{"deuteros-boot-bitmap-bridge-"
        + std::to_string(graphics.generation), true, {}};
    // Transfer the admitted boot budget branch, before the title copies it.
    const auto base = boot->memory().read_linear_range(0x12ff4, 4);
    if (!base || *base != std::vector<std::uint8_t>{0, 8, 0xab, 0})
        return reject("Deuteros boot bitmap base differs");
    for (unsigned i = 0; i < 4; ++i)
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff4U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*base)[i]});
    for (std::size_t i = 0; i < after->size(); ++i) {
        const auto address = 0x12e3aU + i;
        const auto owned = live.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
        if (owned && *owned != (*before)[i] && *owned != (*after)[i])
            return reject("Deuteros boot bitmap bridge conflicts with owned live header");
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*after)[i]});
    }
    result.effects = std::move(effects);
    result.plane_base = bitmap->plane_base;
    result.accepted = true;
    return result;
}

} // namespace eon
