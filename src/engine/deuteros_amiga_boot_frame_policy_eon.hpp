#pragma once

#include "engine/deuteros_amiga_boot_auxiliary_view_handoff_eon.hpp"
#include "engine/deuteros_amiga_bootstrap_frame.hpp"

namespace eon {

struct DeuterosAmigaBootFramePolicyEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t view = 0, load_view_call = 0, load_rgb4_call = 0;
    bool eon_void_returns = false, original_execution_observed = false;
    std::optional<DeuterosAmigaBootstrapFrameSnapshot> frame;
};

// Reconstruct the boot-only presentation at the $133aa return under an
// explicit Eon void-service policy. This is not a statement that the boot
// View is still selected during title execution. The caller must enforce
// that lifecycle boundary before publishing the returned snapshot.
[[nodiscard]] inline DeuterosAmigaBootFramePolicyEon
prepare_deuteros_amiga_boot_frame_policy_eon(std::span<const std::uint8_t> boot_image,
    std::span<const std::uint8_t> auxiliary,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& live) {
    DeuterosAmigaBootFramePolicyEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto handoff = prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(
        boot_image, auxiliary, graphics, live);
    if (!handoff.accepted) { result.error = handoff.error; return result; }
    if (handoff.palette_call != 0x133aa || handoff.palette_viewport != 0x12e12
        || handoff.palette_source != 0x20000 || handoff.palette_library != graphics.library_token)
        return reject("Deuteros boot frame lacks its palette caller");
    // Both calls must be present in the resident boot image. The earlier
    // LoadView takes the first View; the later LoadRGB4 takes its viewport.
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(boot_image,
        {graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
            graphics.library_token, 0x10000, 0x80000});
    if (!boot) return reject("Deuteros boot frame lacks its boot image");
    const auto load_view = boot->memory().read_linear_range(0x131a6, 4);
    const auto palette_call = boot->memory().read_linear_range(0x133a4, 10);
    if (!load_view || *load_view != std::vector<std::uint8_t>{0x4e, 0xae, 0xff, 0x22}
        || !palette_call || (*palette_call)[6] != 0x4e || (*palette_call)[7] != 0xae
        || (*palette_call)[8] != 0xff || (*palette_call)[9] != 0x40)
        return reject("Deuteros boot frame graphics calls differ");
    auto memory = live;
    const auto applied = memory.apply(handoff.effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    // Palette staging is private to the snapshot. Reject conflicting owned
    // bytes rather than overwriting later title state in live memory.
    NativeRuntimeEffectBatch palette{"deuteros-boot-frame-palette-" + std::to_string(graphics.generation), true, {}};
    for (std::size_t i = 0; i < handoff.palette_rgb4.size(); ++i) {
        const auto address = handoff.palette_source + static_cast<std::uint32_t>(2U * i);
        const auto value = handoff.palette_rgb4[i];
        for (unsigned byte = 0; byte < 2; ++byte) {
            const auto part = static_cast<std::uint8_t>(value >> (8U * (1U - byte)));
            const auto location = NativeRuntimeLocation{NativeRuntimeAddressSpace::linear,
                std::nullopt, address + byte};
            const auto owned = memory.read_byte(location);
            if (owned && *owned != part) return reject("Deuteros boot frame palette conflicts with owned memory");
        }
        palette.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value});
    }
    const auto staged = memory.apply(palette);
    if (!staged.accepted) { result.error = staged.error; return result; }
    result.frame = decode_deuteros_amiga_bootstrap_frame(memory.checkpoint(), handoff.plane_base,
        graphics.generation);
    if (!result.frame) return reject("Deuteros boot frame differs from the admitted pixels");
    result.generation = graphics.generation;
    result.view = handoff.view;
    result.load_view_call = 0x131a6;
    result.load_rgb4_call = handoff.palette_call;
    result.eon_void_returns = true;
    result.accepted = true;
    return result;
}

} // namespace eon
