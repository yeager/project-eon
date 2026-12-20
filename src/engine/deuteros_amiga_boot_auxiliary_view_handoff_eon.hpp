#pragma once

#include "data/deuteros_amiga_loader.hpp"
#include "engine/deuteros_amiga_boot_view_bridge_eon.hpp"

namespace eon {

struct DeuterosAmigaBootAuxiliaryViewHandoffEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t view = 0, bitmap = 0, plane_base = 0, stop_before_address = 0;
    std::uint32_t palette_call = 0, palette_viewport = 0, palette_source = 0, palette_library = 0;
    std::array<std::uint16_t, 16> palette_rgb4{};
    bool original_execution_observed = false;
    NativeRuntimeEffectBatch effects;
};

// Reconstruct only the first boot View's plane stores. The auxiliary payload
// is borrowed from the admitted disk, and the boot lifecycle supplies the
// virtual memory-budget decision. This does not select a live View or install
// a palette, Copper list, or display receipt. Conflicting live bytes reject
// the whole handoff before any effects are returned.
[[nodiscard]] inline DeuterosAmigaBootAuxiliaryViewHandoffEon
prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(
    std::span<const std::uint8_t> boot_image, std::span<const std::uint8_t> auxiliary,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& live) {
    DeuterosAmigaBootAuxiliaryViewHandoffEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!graphics.generation || !graphics.library_token
        || graphics.provenance != DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset)
        return reject("Deuteros boot auxiliary handoff lacks a graphics capability");
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(boot_image,
        {graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
            graphics.library_token, 0x10000, 0x80000});
    if (!boot || boot->advance() != 0x12910 || boot->open_boot_trackdisk() != 0x1291c
        || boot->finish_boot_open() != 0x12a6a || boot->begin_display_dispatch() != 0x1300c
        || boot->open_boot_graphics() != 0x13028 || boot->query_boot_memory() != 0x13058
        || !boot->initialize_boot_bitmap())
        return reject("Deuteros boot auxiliary handoff lacks its boot prefix");
    const auto links = boot->initialize_boot_view_links();
    const auto dispatch = boot->memory().read_linear_range(0x12a6a, 20);
    const auto cell = boot->memory().read_linear_range(0x12ff4, 4);
    const auto copy = boot->memory().read_linear_range(0x1335e, 0x50);
    if (!links || !links->accepted || links->view != 0x12e00 || links->bitmap != 0x12e3a
        || !dispatch || !cell || *cell != std::vector<std::uint8_t>{0, 8, 0xab, 0}
        || !copy || to_hex(sha256(*copy)) !=
            "97346bd22736ff7bd92f67f534c3c51f3ae926a0f9b2c6487b5741bb37612c30")
        return reject("Deuteros boot auxiliary handoff lacks its caller or first bitmap");
    const auto branch = evaluate_deuteros_amiga_bootstrap_dispatch(*dispatch, 0x8ab00);
    if (!branch || branch->call_address != 0x12a7e || branch->target != 0x12932)
        return reject("Deuteros boot auxiliary handoff lacks its configured dispatch");

    DeuterosAmigaBootstrapAuxiliaryImage decoded;
    try { decoded = decode_deuteros_amiga_bootstrap_auxiliary(auxiliary); }
    catch (const std::exception&) { return reject("Deuteros boot auxiliary payload was not admitted"); }
    if (decoded.output_address != 0x20000 || decoded.bytes.size() != 0x8400
        || decoded.sha256 != "656ec2f7599a143b5bb6c9a935a9868fe1ebdfaa8d8d5a0e52b3a4391aa7d57d")
        return reject("Deuteros boot auxiliary output differs");

    // Arguments at the next LoadRGB4 call, not a returned service or
    // proof that this palette belongs to the currently selected View.
    for (std::size_t i = 0; i < result.palette_rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>(
            (std::uint16_t{decoded.bytes[i * 2U]} << 8U) | decoded.bytes[i * 2U + 1U]);
        if (color & 0xf000U) return reject("Deuteros boot auxiliary palette is not RGB4");
        result.palette_rgb4[i] = color;
    }
    NativeRuntimeEffectBatch effects{"deuteros-boot-auxiliary-view-handoff-"
        + std::to_string(graphics.generation), true, {}};
    effects.effects.reserve(32000);
    // $1336a..$13394 copies one word per plane, 4,000 times. The
    // source starts at $20020 and the four destinations are 8,000 apart.
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        for (std::uint32_t word = 0; word < 4000; ++word) {
            const auto source = 0x20U + (word * 4U + plane) * 2U;
            for (std::uint32_t byte = 0; byte < 2; ++byte) {
                const auto address = 0x8ab00U + plane * 8000U + word * 2U + byte;
                const auto value = decoded.bytes[source + byte];
                const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address};
                const auto owned = live.read_byte(location);
                if (owned && *owned != value)
                    return reject("Deuteros boot auxiliary handoff conflicts with owned plane bytes");
                effects.effects.push_back({effects.effects.size() + 1U, location,
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
            }
        }
    }
    result.generation = graphics.generation;
    result.view = 0x12e00;
    result.bitmap = 0x12e3a;
    result.plane_base = 0x8ab00;
    result.stop_before_address = 0x133aa;
    result.palette_call = 0x133aa;
    result.palette_viewport = 0x12e12;
    result.palette_source = 0x20000;
    result.palette_library = graphics.library_token;
    result.effects = std::move(effects);
    result.accepted = true;
    return result;
}

} // namespace eon
