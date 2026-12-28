#pragma once

#include "engine/deuteros_amiga_earth_zoom_callback_eon.hpp"

#include <array>
#include <stdexcept>

namespace eon::test {

// The display hashes are from the pinned ADF executing $325b8 through
// $20cee on an M68000 with deterministic initial display and saved buffers.
inline void check_deuteros_amiga_earth_zoom_return(std::span<const std::uint8_t> disk) {
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    require(disk.size() == 0xdc000 && to_hex(sha256(disk)) ==
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38",
        "Earth zoom return requires its pinned ADF");
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"earth-zoom-return-fixture", true, {}};
    const auto byte = [&](std::uint32_t at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto source = [&](std::uint32_t at, unsigned size) {
        for (unsigned i = 0; i < size; ++i) byte(at + i, disk[at + i + 0x5b000U]);
    };
    for (const auto& [at, size] : std::array<std::pair<std::uint32_t, unsigned>, 42>{{
        {0x32444, 0x22}, {0x325b8, 0x106}, {0x31aec, 0x2dc}, {0x319e8, 0x36},
        {0x41bb4, 0xbe}, {0x41644, 14}, {0x6f412, 290}, {0x41124, 6}, {0x41166, 1},
        {0x31a20, 0xcc}, {0x31894, 0x4e}, {0x41ad2, 0xe2}, {0x41eb0, 0x82},
        {0x411be, 0xd0}, {0x41170, 0x46}, {0x625fe, 972}, {0x416a6, 14},
        {0x318e2, 0x50}, {0x319d6, 0x12}, {0x2d3de, 0x1c}, {0x2db40, 0x94},
        {0x2d53c, 0x40}, {0x2dbe0, 4}, {0x41334, 14}, {0x41342, 14}, {0x4128e, 14},
        {0x1cf2d, 17}, {0x1d002, 8}, {0x20cee, 0x12}, {0x326be, 10},
        {0x75582, 6303}, {0x7445a, 31}, {0x44f10, 2272}, {0x43940, 1152},
        {0x365e2, 0x8c}, {0x36670, 0x78}, {0x365d3, 0xf}, {0x1fb9a, 24},
        {0x1fa00, 0x40}, {0x1fbe6, 0x3c}, {0x1fc22, 0xe8}, {0x1f46e, 0x2f8}}}) source(at, size);
    for (const auto& [at, size] : std::array<std::pair<std::uint32_t, unsigned>, 7>{{
        {0x1f78e, 0xc8}, {0x1f8ec, 0x80}, {0x1da32, 11}, {0x1c6e6, 2},
        {0x74e32, 451}, {0x41faa + 4 * 0xb9, 4}, {0x41faa + 4 * 0x6e, 4}}}) source(at, size);
    source(0x2f926, 0x1c); source(0x2d3c0, 0x1e); source(0x3fbf8, 0xb8);
    source(0x24082, 0x5a); source(0x40b66, 10); source(0x40cc5, 14);
    source(0x1fede, 32); source(0x1cf20, 13);
    source(0x3f752, 1); source(0x3f7be, 2); source(0x3f894, 14);
    const auto number = [&](std::uint32_t at, std::uint32_t value, unsigned size) {
        for (unsigned i = 0; i < size; ++i)
            byte(at + i, static_cast<std::uint8_t>(value >> (8U * (size - i - 1U))));
    };
    constexpr std::uint32_t display = 0x90000;
    const auto pattern = [&](std::uint32_t at, unsigned size, std::uint32_t state) {
        for (unsigned i = 0; i < size; ++i) {
            state ^= state << 13U; state ^= state >> 17U; state ^= state << 5U;
            byte(at + i, static_cast<std::uint8_t>(state));
        }
    };
    pattern(display, 0x7d00, 0x73c2a419); pattern(0x2ccc0, 0x700, 0x73c2a41a);
    number(0x1f168, display, 4); number(0x19d28, 0x19e04, 4); number(0x19e04, 1, 2);
    number(0x1c33a, 1, 1); number(0x22d34, 6, 2); number(0x19e06, 1, 1);
    number(0x19e08, 0, 1); number(0x31870, 0, 1); number(0x1c5da, 0x0c33, 2);
    number(0x1f97c, 0x1c482, 4); number(0x1f99c, 0x1f46e, 4); number(0x1f9a0, 1, 4);
    number(0x1f96c, 0x1f964, 4); number(0x1f970, 0x1f8ec, 4);
    number(0x1f98c, 0, 3); number(0x1fe54, 0, 1); number(0x1f994, 40, 4);
    number(0x1f998, 0x1f40, 4); number(0x19d16, 0x19d84, 4);
    number(0x19d84 + 30, 1234, 2); number(0x1a376 + 6, 42, 1);
    number(0x1a376, 0, 2); number(0x1a0ae, 0, 1); number(0x19d2c, 0x19e0a, 4);
    number(0x19e0a, 0, 4); number(0x19e0e, 0, 4); number(0x19d30, 0x1a376, 4);
    number(0x31874, 0, 1); number(0x222aa, 0x20d62, 4);
    number(0x1c482 + 0x93 * 2, 0x1cf2d - 0x1c482, 2);
    number(0x1c482 + 0x92 * 2, 0x1cf20 - 0x1c482, 2);
    number(0x1c482 + 0x9f * 2, 0x1d002 - 0x1c482, 2);
    require(memory.apply(seed).accepted, "Earth zoom return fixture rejected");
    DeuterosAmigaEarthZoomPixelsEon pixels;
    pixels.accepted = pixels.eon_rendered = true; pixels.generation = pixels.host_event_count = 1;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1; graphics.display_base = display; graphics.display_byte_count = 0x7d00;
    const auto initial = memory;
    auto corrupt = memory;
    require(corrupt.apply({"earth-zoom-return-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x31aec}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted, "Earth zoom corruption fixture rejected");
    const auto revision = corrupt.revision();
    require(!project_deuteros_amiga_earth_zoom_return_prefix(pixels, graphics, corrupt).accepted
        && corrupt.revision() == revision, "Earth zoom accepted corrupted source");
    const auto prefix = project_deuteros_amiga_earth_zoom_return_prefix(pixels, graphics, memory);
    require(prefix.accepted && prefix.stop_before_address == 0x31b46, "Earth zoom prefix rejected");
    require(to_hex(sha256(*memory.read_linear_range(display, 0x7d00))) ==
        "2aa8cb536ea5e687ec94d8707ef7737645bf0912e5dbacec72df3baffaa402a6",
        "Earth zoom prefix display differs");
    const auto text = project_deuteros_amiga_earth_zoom_text(prefix, graphics, memory);
    if (!text.accepted) throw std::runtime_error(text.error);
    require(text.accepted && text.text_key == "deuteros.amiga.earth-shuttle.resource-label",
        "Earth zoom resource text rejected");
    require(to_hex(sha256(*memory.read_linear_range(display, 0x7d00))) ==
        "46bcd710188981e2acb12727ec5313f14953926ce2e0cd11c8aca1d43cc876df",
        "Earth zoom text display differs");
    const auto panel = project_deuteros_amiga_earth_zoom_panel(text, graphics, memory);
    require(panel.accepted && panel.stop_before_address == 0x20d62 && panel.installed_map == 0x216ec,
        "Earth zoom panel rejected");
    require(memory.read_linear_range(0x222b6, 4)
        == std::optional{std::vector<std::uint8_t>{0, 2, 0x18, 0x50}},
        "Earth zoom secondary hit table was not installed");
    require(to_hex(sha256(*memory.read_linear_range(display, 0x7d00))) ==
        "9273d216b4897f180dd1b7f45565ac6eb1f676ef9d4c3ebb9fa35569ff9b4bb1",
        "Earth zoom panel display differs");
    auto occupied = initial;
    const auto occupied_prefix = project_deuteros_amiga_earth_zoom_return_prefix(pixels, graphics, occupied);
    const auto occupied_text = project_deuteros_amiga_earth_zoom_text(occupied_prefix, graphics, occupied);
    require(occupied_text.accepted, "Earth zoom occupied text rejected");
    require(occupied.apply({"earth-zoom-occupied-fixture", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e0a}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c2}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 0x4102},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c4}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 21}}}).accepted, "Earth zoom occupied fixture rejected");
    const auto occupied_panel = project_deuteros_amiga_earth_zoom_panel(occupied_text, graphics, occupied);
    if (!occupied_panel.accepted) throw std::runtime_error(occupied_panel.error);
    require(occupied_panel.bay_labels == std::array<std::uint16_t, 4>{0x92, 0x93, 0x93, 0x93},
        "Earth zoom occupied labels differ");
    require(occupied.read_linear_range(display, 0x7d00) != memory.read_linear_range(display, 0x7d00),
        "Earth zoom occupied panel did not change");
    auto detached = panel; detached.original_execution_observed = true;
    const auto before = memory.revision();
    require(!advance_deuteros_amiga_earth_zoom_callback_selector(detached, memory).accepted
        && memory.revision() == before, "Earth zoom accepted detached callback");
    // The title loader copies the selected 0x2880-byte language workspace
    // into $1c482 before these routines run. Compare complete displays with
    // the M68000 reference for both selected tables.
    struct Language {
        std::size_t source;
        std::string_view key, display_hash;
    };
    for (const auto& language : std::array<Language, 2>{{
        {0x13400, "deuteros.amiga.earth-shuttle.resource-label-french",
            "1c1b7dc5e6d92803d6df257bc36bb46458b4c60a957ab05068ff0d307caf3e75"},
        {0x15c80, "deuteros.amiga.earth-shuttle.resource-label-german",
            "6eea065011d162f297548dfcac4a2f0a4a4943a767c0fd6242aaa2d41374f25a"}}}) {
        auto localized = initial;
        NativeRuntimeEffectBatch workspace{"earth-zoom-selected-language", true, {}};
        for (std::uint32_t i = 0; i < 0x2880; ++i)
            workspace.effects.push_back({workspace.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c482U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                disk[language.source + i]});
        require(localized.apply(workspace).accepted, "Earth zoom language workspace rejected");
        const auto local_prefix = project_deuteros_amiga_earth_zoom_return_prefix(pixels, graphics, localized);
        require(local_prefix.accepted, "Earth zoom localized prefix rejected");
        const auto local_text = project_deuteros_amiga_earth_zoom_text(local_prefix, graphics, localized);
        require(local_text.accepted && local_text.text_key == language.key, "Earth zoom localized text rejected");
        if (language.source == 0x15c80) {
            auto occupied = localized;
            require(occupied.apply({"earth-zoom-german-occupied-fixture", true, {
                {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e0a}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::big_endian, 2},
                {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::big_endian, 0x4103},
                {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197cc}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, 21}}}).accepted, "Earth zoom German occupied fixture rejected");
            const auto occupied_panel = project_deuteros_amiga_earth_zoom_panel(local_text, graphics, occupied);
            if (!occupied_panel.accepted) throw std::runtime_error(occupied_panel.error);
            require(occupied_panel.bay_labels == std::array<std::uint16_t, 4>{0x92, 0x93, 0x93, 0x93},
                "Earth zoom German occupied labels differ");
        }
        const auto local_panel = project_deuteros_amiga_earth_zoom_panel(local_text, graphics, localized);
        require(local_panel.accepted, "Earth zoom localized panel rejected");
        require(to_hex(sha256(*localized.read_linear_range(display, 0x7d00))) == language.display_hash,
            "Earth zoom localized panel differs from source");
    }
}

} // namespace eon::test
