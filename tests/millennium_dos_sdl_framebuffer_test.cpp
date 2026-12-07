#include "engine/millennium_dos_sdl_framebuffer.hpp"

#include <cassert>
#include <array>
#include <string>

namespace {

eon::MillenniumDosVideoDriverEonCheckpoint driver_profile(
    const eon::MillenniumDosVideoDriverKind kind) {
    eon::MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = kind;
    driver.exact_leaf_hash_admitted = true;
    driver.driver_bytes_loaded = true;
    driver.eon_owned_vector_installed = true;
    driver.video_mode_request.eon_provenance = true;
    if (kind == eon::MillenniumDosVideoDriverKind::mcga) {
        driver.video_mode_request.mode = 0x13;
        driver.video_mode_request.width = 320;
        driver.video_mode_request.height = 200;
    } else {
        driver.video_mode_request.mode = 0x0e;
        driver.video_mode_request.width = 640;
        driver.video_mode_request.height = 200;
    }
    return driver;
}

eon::MillenniumDosVideoFunctionZeroEonCheckpoint function_zero(
    const eon::MillenniumDosVideoDriverKind kind,
    const std::uint8_t mode, const std::uint64_t generation = 7) {
    eon::MillenniumDosVideoFunctionZeroEonCheckpoint checkpoint;
    checkpoint.generation = generation;
    checkpoint.driver_kind = kind;
    checkpoint.requested_mode = mode;
    return checkpoint;
}

} // namespace

int test_millennium_dos_sdl_framebuffer_policy() {
    std::string error;
    const auto mcga = eon::millennium_dos_sdl_framebuffer_spec(
        driver_profile(eon::MillenniumDosVideoDriverKind::mcga),
        function_zero(eon::MillenniumDosVideoDriverKind::mcga, 0x13), error);
    assert(mcga && error.empty());
    assert(mcga->generation == 7
        && mcga->driver_kind == eon::MillenniumDosVideoDriverKind::mcga
        && mcga->requested_dos_mode == 0x13
        && mcga->width == 320 && mcga->height == 200
        && mcga->pixel_format == SDL_PIXELFORMAT_RGBA32
        && mcga->bytes_per_pixel == 4);

    const auto ega = eon::millennium_dos_sdl_framebuffer_spec(
        driver_profile(eon::MillenniumDosVideoDriverKind::ega640),
        function_zero(eon::MillenniumDosVideoDriverKind::ega640, 0x0e, 9), error);
    assert(ega && error.empty());
    assert(ega->generation == 9
        && ega->driver_kind == eon::MillenniumDosVideoDriverKind::ega640
        && ega->requested_dos_mode == 0x0e
        && ega->width == 640 && ega->height == 200);

    auto invalid_driver = driver_profile(eon::MillenniumDosVideoDriverKind::mcga);
    invalid_driver.video_mode_request.sdl_applied = true;
    assert(!eon::millennium_dos_sdl_framebuffer_spec(invalid_driver,
        function_zero(eon::MillenniumDosVideoDriverKind::mcga, 0x13), error));
    assert(!error.empty());

    invalid_driver = driver_profile(eon::MillenniumDosVideoDriverKind::mcga);
    invalid_driver.video_mode_request.width = 640;
    assert(!eon::millennium_dos_sdl_framebuffer_spec(invalid_driver,
        function_zero(eon::MillenniumDosVideoDriverKind::mcga, 0x13), error));
    assert(!error.empty());

    assert(!eon::millennium_dos_sdl_framebuffer_spec(
        driver_profile(eon::MillenniumDosVideoDriverKind::mcga),
        function_zero(eon::MillenniumDosVideoDriverKind::mcga, 0x0e), error));
    assert(!error.empty());

    assert(!eon::millennium_dos_sdl_framebuffer_spec(
        driver_profile(eon::MillenniumDosVideoDriverKind::mcga),
        function_zero(eon::MillenniumDosVideoDriverKind::mcga, 0x13, 0), error));
    assert(!error.empty());

    invalid_driver = driver_profile(eon::MillenniumDosVideoDriverKind::mcga);
    invalid_driver.exact_leaf_hash_admitted = false;
    assert(!eon::millennium_dos_sdl_framebuffer_spec(invalid_driver,
        function_zero(eon::MillenniumDosVideoDriverKind::mcga, 0x13), error));
    assert(!error.empty());

    // This policy provides pixel geometry only; it creates no backend result,
    // mode outcome, or DOS register value.
    const auto no_dos_result = function_zero(
        eon::MillenniumDosVideoDriverKind::mcga, 0x13);
    assert(!no_dos_result.backend_result && !no_dos_result.outcome
        && !no_dos_result.display_backend_applied
        && !no_dos_result.original_bios_observed);

    eon::NativeRuntimeMemory planar_memory;
    eon::NativeRuntimeEffectBatch planar_writes{"ega-overlay-test", true, {}};
    for (std::size_t plane = 0; plane < 4; ++plane) {
        planar_writes.effects.push_back({plane + 1U,
            {eon::NativeRuntimeAddressSpace::ega_planar,
                static_cast<std::uint16_t>(plane), 0},
            eon::MemoryTransferElementWidth::byte,
            eon::NativeRuntimeByteOrder::little_endian,
            plane == 0 ? 0x80U : 0U});
    }
    const auto planar_applied = planar_memory.apply(planar_writes);
    assert(planar_applied.accepted);
    std::array<eon::MillenniumDosVirtualVgaEonRgb6, 16> palette{};
    palette[0] = {2, 3, 4};
    palette[1] = {63, 0, 32};
    const auto overlay = eon::millennium_dos_ega_planar_overlay_rgba(
        planar_memory.checkpoint(), palette, error);
    assert(overlay && error.empty() && overlay->size() == 640U * 200U * 4U);
    assert((*overlay)[0] == 255 && (*overlay)[1] == 0
        && (*overlay)[2] == 130 && (*overlay)[3] == 255);
    assert((*overlay)[4] == 8 && (*overlay)[5] == 12
        && (*overlay)[6] == 16 && (*overlay)[7] == 255);
    assert((*overlay)[8U * 4U + 3U] == 0);
    return 0;
}
