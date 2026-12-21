#pragma once

#include "engine/deuteros_amiga_nested_initializer_pass_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedPaletteEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t palette_source = 0x1ed24, viewport = 0x12e12;
    std::uint32_t library_token = 0, return_address = 0x20d0e, stop_before_address = 0x20d12;
    std::uint16_t next_d0_word = 0;
    std::array<std::uint16_t, 8> rgb4{};
    bool eon_load_rgb4 = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedPaletteEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedPaletteEonCheckpoint checkpoint;
};

// Execute the local $41170 prefix and Eon's bounded LoadRGB4 subset.
// The library target is an owned token and no original return is observed.
[[nodiscard]] inline DeuterosAmigaNestedPaletteEonResult
advance_deuteros_amiga_nested_palette(
    const DeuterosAmigaNestedInitializerPassEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaNestedPaletteEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!previous.eon_completed || !previous.generation || previous.generation != graphics.generation
        || previous.return_address != 0x20d04 || previous.stop_before_address != 0x20d08)
        return reject("Deuteros nested palette lacks its owned caller");
    if (!graphics.library_token || read(0x12fec, 4) != std::optional{graphics.library_token})
        return reject("Deuteros nested palette lacks its owned graphics library");
    if (!matches(0x20d08, 0x10, "67d0ff391bce4a1ef3b9e21efad60d9d852b85f38bc0118e14f15976496e6537"))
        return reject("Deuteros nested palette caller code differs");
    if (!matches(0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || read(0x4115a, 1) != std::optional<std::uint32_t>{0})
        return reject("Deuteros nested palette helper code or branch differs");
    if (!matches(0x410dc, 6, "801e455141015ea76c2961145e02fdd9e23ab2ed6c204e16371e10b382340fa8"))
        return reject("Deuteros nested palette color source differs");
    // The helper overwrites $1ed2e..$1ed33 before loading RGB4.
    // Other screen operations can change those six bytes between visits.
    if (!matches(0x1ed24, 10, "ab8b541d0269adfb083a42c34462f0aead0d10e8f72fb340ce43349dc2c3f843")
        || !matches(0x1ed34, 24, "9aff4e2b745f1f2dea5c79113c32d94f8773eaa59b1726d9b42a5107045fbf54")
        || !memory.read_linear_range(0x1ed2e, 6))
        return reject("Deuteros nested palette initial destination differs");
    const auto colors = memory.read_linear_range(0x410dc, 6);
    if (!colors) return reject("Deuteros nested palette source is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-nested-palette-" + std::to_string(previous.generation)
        + std::string(scope) + "-visit-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x202b8, MemoryTransferElementWidth::byte, 0);
    add(0x1ed2e, MemoryTransferElementWidth::longword,
        (std::uint32_t{(*colors)[0]} << 24U) | (std::uint32_t{(*colors)[1]} << 16U)
        | (std::uint32_t{(*colors)[2]} << 8U) | (*colors)[3]);
    add(0x1ed32, MemoryTransferElementWidth::word,
        (std::uint32_t{(*colors)[4]} << 8U) | (*colors)[5]);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    const auto palette = next.read_linear_range(0x1ed24, 16);
    if (!palette || to_hex(sha256(*palette)) !=
        "682d1be11870b0731dbab5e117c01a3df46fc9d3f87ffd0982b191616d6c5763")
        return reject("Deuteros nested LoadRGB4 palette differs from the admitted result");
    for (std::size_t i = 0; i < result.checkpoint.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*palette)[i * 2U]} << 8U)
            | (*palette)[i * 2U + 1U]);
        if (color & 0xf000U) return reject("Deuteros nested palette contains a non-RGB4 word");
        result.checkpoint.rgb4[i] = color;
    }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.library_token = graphics.library_token;
    result.checkpoint.next_d0_word = 0x1e;
    result.checkpoint.eon_load_rgb4 = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
