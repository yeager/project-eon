#pragma once

#include "engine/deuteros_amiga_boot_view_bridge_eon.hpp"

namespace eon {

// Replays the bounded boot policy privately, including explicitly supplied
// Eon library returns. Transfer only second caller stores, never OS effects.
[[nodiscard]] inline DeuterosAmigaBootSecondViewEonResult
prepare_deuteros_amiga_boot_second_view_bridge_eon(std::span<const std::uint8_t> image,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& live) {
    DeuterosAmigaBootSecondViewEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!graphics.generation || !graphics.library_token
        || graphics.provenance != DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset)
        return reject("Deuteros second View bridge lacks graphics capability");
    const auto first_link = live.read_linear_range(0x12e66, 4);
    const auto first_view = live.read_linear_range(0x12e00, 4);
    if (!first_link || !first_view
        || *first_link != std::vector<std::uint8_t>{0, 1, 0x2e, 0x3a}
        || *first_view != std::vector<std::uint8_t>{0, 1, 0x2e, 0x12})
        return reject("Deuteros second View bridge lacks the installed first View");
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(image,
        {graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
            graphics.library_token, 0x10000, 0x80000});
    if (!boot) return reject("Deuteros second View bridge lacks its boot image");
    // The pending graphics service may not yet have stored its token. Check
    // owned bytes against the resident boot preimage or the actual capability;
    // never transfer the token as part of the second caller's stores.
    for (std::uint32_t i = 0; i < 4; ++i) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fecU + i};
        const auto owned = live.read_byte(location);
        const auto before = boot->memory().read_byte(location);
        const auto expected = static_cast<std::uint8_t>(graphics.library_token >> (24U - 8U * i));
        if (!before || (owned && *owned != *before && *owned != expected))
            return reject("Deuteros second View bridge conflicts with the graphics token");
    }
    if (boot->advance() != 0x12910 || boot->open_boot_trackdisk() != 0x1291c
        || boot->finish_boot_open() != 0x12a6a || boot->begin_display_dispatch() != 0x1300c
        || boot->open_boot_graphics() != 0x13028 || boot->query_boot_memory() != 0x13058
        || !boot->initialize_boot_bitmap() || !boot->initialize_boot_view_links())
        return reject("Deuteros second View bridge lacks its boot prefix");
    const auto before = boot->memory();
    std::string boot_error;
    const auto second = boot->initialize_boot_second_view(&boot_error);
    if (!second) {
        result.error = "Deuteros second View bridge: " + boot_error;
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-boot-second-view-bridge-"
        + std::to_string(graphics.generation), true, {}};
    for (const auto& effect : second->effects.effects) {
        const auto address = static_cast<std::uint32_t>(effect.location.offset);
        const auto width = static_cast<std::uint32_t>(effect.width);
        for (std::uint32_t i = 0; i < width; ++i) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address + i};
            const auto owned = live.read_byte(location);
            const auto old = before.read_byte(location);
            const auto updated = boot->memory().read_byte(location);
            if (!old || !updated || (owned && *owned != *old && *owned != *updated))
                return reject("Deuteros second View bridge conflicts with live structures");
            effects.effects.push_back({effects.effects.size() + 1U, location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *updated});
        }
    }
    result = *second;
    result.effects = std::move(effects);
    return result;
}

} // namespace eon
