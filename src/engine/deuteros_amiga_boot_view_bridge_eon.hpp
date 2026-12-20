#pragma once

#include "engine/deuteros_amiga_bootstrap_lifecycle.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaBootViewBridgeEonResult {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    bool original_execution_observed = false;
};

// Recreate the first caller's explicit structure stores only. The previous
// bitmap bridge must have installed the bitmap header in live memory first.
// No library-generated Copper lists or second View are transferred.
[[nodiscard]] inline DeuterosAmigaBootViewBridgeEonResult
prepare_deuteros_amiga_boot_view_bridge_eon(std::span<const std::uint8_t> image,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& live) {
    DeuterosAmigaBootViewBridgeEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!graphics.generation || !graphics.library_token
        || graphics.provenance != DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset)
        return reject("Deuteros boot View bridge lacks its graphics capability");
    const DeuterosAmigaBootstrapExecResources resources{
        graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
        graphics.library_token, 0x10000, 0x80000};
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(image, resources);
    if (!boot || boot->advance() != 0x12910 || boot->open_boot_trackdisk() != 0x1291c
        || boot->finish_boot_open() != 0x12a6a || boot->begin_display_dispatch() != 0x1300c
        || boot->open_boot_graphics() != 0x13028 || boot->query_boot_memory() != 0x13058
        || !boot->initialize_boot_bitmap())
        return reject("Deuteros boot View bridge cannot establish the boot bitmap");
    const auto header_before = boot->memory().read_linear_range(0x12e3a, 24);
    const auto before = boot->memory();
    const auto links = boot->initialize_boot_view_links();
    if (!links || !links->accepted) return reject("Deuteros boot View caller was not admitted");
    const auto header_after = boot->memory().read_linear_range(0x12e3a, 24);
    const auto live_header = live.read_linear_range(0x12e3a, 24);
    if (!header_before || !header_after || !live_header
        || (live_header != header_before && live_header != header_after))
        return reject("Deuteros boot View bridge requires the installed bitmap header");
    NativeRuntimeEffectBatch effects{"deuteros-boot-view-bridge-" + std::to_string(graphics.generation), true, {}};
    for (const auto& effect : links->effects.effects) {
        const auto address = static_cast<std::uint32_t>(effect.location.offset);
        const auto width = static_cast<std::uint32_t>(effect.width);
        for (std::uint32_t i = 0; i < width; ++i) {
            const auto location = NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, address + i};
            const auto owned = live.read_byte(location);
            const auto old = before.read_byte(location);
            const auto updated = boot->memory().read_byte(location);
            if (!old || !updated || (owned && *owned != *old && *owned != *updated))
                return reject("Deuteros boot View bridge conflicts with owned live structures");
            effects.effects.push_back({effects.effects.size() + 1U, location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *updated});
        }
    }
    result.effects = std::move(effects);
    result.accepted = true;
    return result;
}

} // namespace eon
