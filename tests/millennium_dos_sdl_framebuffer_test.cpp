#include "engine/millennium_dos_sdl_framebuffer.hpp"
#include "engine/millennium_dos_title_ega_retrace_clock.hpp"

#include <cassert>
#include <algorithm>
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
    {
        eon::MillenniumDosTitleEgaRetraceClock clock;
        std::vector<std::uint64_t> ticks;
        const auto deliver = [&](const std::uint64_t tick) {
            ticks.push_back(tick);
            return true;
        };
        clock.advance(0, 7, deliver);
        clock.advance(33'333'333, 7, deliver);
        clock.advance(66'666'666, 7, deliver);
        clock.advance(100'000'000, 7, deliver);
        assert((ticks == std::vector<std::uint64_t>{1, 2, 3, 4, 5}));
        clock.advance(900'000'000, 8, deliver);
        assert(ticks.size() == 5);
        clock.advance(1'100'000'000, 8, deliver);
        assert(ticks.size() == 13 && ticks[5] == 1 && ticks.back() == 8);
        unsigned attempts = 0;
        clock.advance(1'120'000'000, 8, [&](const std::uint64_t tick) {
            ++attempts;
            assert(tick == 9);
            return false;
        });
        assert(attempts == 1);
        clock.suspend();
        clock.advance(5'000'000'000, 8, deliver);
        assert(ticks.size() == 13);
        clock.advance(5'020'000'000, 8, deliver);
        assert(ticks.back() == 9);
        clock.reset();
        clock.advance(2'000'000'000, 8, deliver);
        clock.advance(2'020'000'000, 8, deliver);
        assert(ticks.back() == 1);
    }
    std::string error;
    using Color = eon::MillenniumDosVirtualVgaEonRgb6;
    assert((eon::millennium_dos_ega_attribute_color(0) == std::optional<Color>{Color{0, 0, 0}}));
    assert((eon::millennium_dos_ega_attribute_color(1) == std::optional<Color>{Color{0, 0, 42}}));
    assert((eon::millennium_dos_ega_attribute_color(0x20) == std::optional<Color>{Color{21, 0, 0}}));
    assert((eon::millennium_dos_ega_attribute_color(0x14) == std::optional<Color>{Color{42, 21, 0}}));
    assert((eon::millennium_dos_ega_attribute_color(0x3f) == std::optional<Color>{Color{63, 63, 63}}));
    assert(!eon::millennium_dos_ega_attribute_color(0x40));
    for (unsigned value = 0; value < 64; ++value) {
        const auto color = eon::millennium_dos_ega_attribute_color(static_cast<std::uint8_t>(value));
        assert(color && color->red <= 63 && color->green <= 63 && color->blue <= 63);
    }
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
    {
        auto invalid_palette = palette;
        invalid_palette[1].red = 64;
        assert(!eon::millennium_dos_ega_planar_overlay_rgba(
            planar_memory.checkpoint(), invalid_palette, error));
        assert(error == "EGA palette contains a non-RGB6 color");
        invalid_palette = palette;
        invalid_palette[0].blue = 255;
        assert(!eon::millennium_dos_ega_planar_overlay_rgba(
            planar_memory.checkpoint(), invalid_palette, error));
        assert(error == "EGA palette contains a non-RGB6 color");
    }
    eon::NativeRuntimeEffectBatch offscreen{"ega-offscreen-test", true, {
        {1, {eon::NativeRuntimeAddressSpace::ega_planar, 2, 0xffff},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 0x80}}};
    assert(planar_memory.apply(offscreen).accepted);
    const auto with_offscreen = eon::millennium_dos_ega_planar_overlay_rgba(
        planar_memory.checkpoint(), palette, error);
    assert(with_offscreen && *with_offscreen == *overlay && error.empty());
    const auto planar_cells = planar_memory.display_cells();
    const auto display_overlay = eon::millennium_dos_ega_planar_overlay_rgba(planar_cells, palette, error);
    assert(display_overlay && *display_overlay == *overlay);
    {
        auto duplicate = planar_cells;
        duplicate.push_back(duplicate.front());
        const auto identical = eon::millennium_dos_ega_planar_overlay_rgba(duplicate, palette, error);
        assert(identical && *identical == *overlay);
        duplicate.back().value ^= 0x80U;
        assert(!eon::millennium_dos_ega_planar_overlay_rgba(duplicate, palette, error));
        assert(error == "EGA planar runtime memory contains conflicting cells");
        std::reverse(duplicate.begin(), duplicate.end());
        assert(!eon::millennium_dos_ega_planar_overlay_rgba(duplicate, palette, error));
    }
    auto invalid = planar_memory.checkpoint();
    invalid.initialized_bytes.back().location.offset = 0x10000;
    assert(!eon::millennium_dos_ega_planar_overlay_rgba(invalid, palette, error));

    eon::NativeRuntimeMemory mcga_memory;
    eon::NativeRuntimeEffectBatch mcga_writes{"mcga-overlay-test", true, {
        {1, {eon::NativeRuntimeAddressSpace::dos_segmented, 0xa000, 0},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 7},
        {2, {eon::NativeRuntimeAddressSpace::dos_segmented, 0x9fff, 0x11},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 8},
        {3, {eon::NativeRuntimeAddressSpace::dos_segmented, 0xa000, 64000},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 7}}};
    assert(mcga_memory.apply(mcga_writes).accepted);
    std::array<std::optional<Color>, 256> dac{};
    dac[7] = Color{63, 0, 32};
    const auto mcga_overlay = eon::millennium_dos_mcga_overlay_rgba(mcga_memory.checkpoint(), dac, error);
    assert(mcga_overlay && error.empty() && mcga_overlay->size() == 320U * 200U * 4U);
    assert((*mcga_overlay)[0] == 255 && (*mcga_overlay)[2] == 130 && (*mcga_overlay)[3] == 255);
    assert((*mcga_overlay)[7] == 0); // Unknown DAC entry stays transparent.
    dac[8] = Color{64, 0, 0};
    assert(!eon::millennium_dos_mcga_overlay_rgba(mcga_memory.checkpoint(), dac, error));
    dac[8].reset();
    eon::NativeRuntimeEffectBatch linear_copy{"mcga-linear-copy-test", true, {
        {1, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0xa0000},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 9}}};
    assert(mcga_memory.apply(linear_copy).accepted);
    dac[9] = Color{0, 63, 0};
    // A raw checkpoint has no cross-address write ordering. Conflicting
    // aliases must remain transparent until supplied as resolved display cells.
    const auto unresolved = eon::millennium_dos_mcga_overlay_rgba(mcga_memory.checkpoint(), dac, error);
    assert(!unresolved);
    const auto copied = eon::millennium_dos_mcga_overlay_rgba(mcga_memory.display_cells(), dac, error);
    assert(copied && (*copied)[0] == 0 && (*copied)[1] == 255 && (*copied)[3] == 255);
    const auto mcga_cells = mcga_memory.display_cells();
    const auto display_copy = eon::millennium_dos_mcga_overlay_rgba(mcga_cells, dac, error);
    assert(display_copy && *display_copy == *copied);
    // Physical aliases retain their raw evidence while presentation follows
    // source write order, including repeated writes and snapshot isolation.
    using Space = eon::NativeRuntimeAddressSpace;
    using Width = eon::MemoryTransferElementWidth;
    using Order = eon::NativeRuntimeByteOrder;
    const auto saved = mcga_memory;
    assert(mcga_memory.apply({"alias-later", true, {
        {1, {Space::dos_segmented, 0x9fff, 0x10}, Width::byte, Order::little_endian, 7},
        {2, {Space::dos_segmented, 0xa000, 0}, Width::byte, Order::little_endian, 9},
        {3, {Space::linear, std::nullopt, 0xa0000}, Width::byte, Order::little_endian, 7},
        {4, {Space::dos_segmented, 0x9fff, 0x10}, Width::byte, Order::little_endian, 9}
    }}).accepted == false); // Duplicate raw locations remain inadmissible.
    assert(mcga_memory.apply({"alias-later", true, {
        {1, {Space::linear, std::nullopt, 0xa0000}, Width::byte, Order::little_endian, 7},
        {2, {Space::dos_segmented, 0xa000, 0}, Width::byte, Order::little_endian, 7},
        {3, {Space::dos_segmented, 0x9fff, 0x10}, Width::byte, Order::little_endian, 9}
    }}).accepted);
    assert(mcga_memory.read_byte({Space::linear, std::nullopt, 0xa0000}) == 7);
    assert(mcga_memory.read_byte({Space::dos_segmented, 0xa000, 0}) == 7);
    const auto latest = eon::millennium_dos_mcga_overlay_rgba(mcga_memory.display_cells(), dac, error);
    const auto old = eon::millennium_dos_mcga_overlay_rgba(saved.display_cells(), dac, error);
    assert(latest && (*latest)[1] == 255 && old && *old == *copied);
    assert(mcga_memory.apply({"alias-rewrite", true, {
        {1, {Space::dos_segmented, 0xa000, 0}, Width::byte, Order::little_endian, 7}
    }}).accepted);
    const auto rewritten = eon::millennium_dos_mcga_overlay_rgba(mcga_memory.display_cells(), dac, error);
    assert(rewritten && (*rewritten)[0] == 255 && (*rewritten)[1] == 0);
    return 0;
}
