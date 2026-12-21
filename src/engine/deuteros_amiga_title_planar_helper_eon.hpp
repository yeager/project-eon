#pragma once

#include "engine/deuteros_amiga_post_title_text_eon.hpp"

namespace eon {

struct DeuterosAmigaTitlePlanarHelperEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0;
    std::uint32_t stop_before_address = 0x20bea;
    bool eon_copied = false, original_execution_observed = false;
};

struct DeuterosAmigaTitlePlanarHelperEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitlePlanarHelperEonCheckpoint checkpoint;
};

// The first $41a68 call in the title loop copies a rectangular four-plane
// image. Its source has a 112-byte row stride and the display a 40-byte
// stride. Stop before the caller restores D7.
[[nodiscard]] inline DeuterosAmigaTitlePlanarHelperEonResult
advance_deuteros_amiga_title_planar_helper(
    const DeuterosAmigaPostTitleTextEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaTitlePlanarHelperEonResult result;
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
        || previous.stop_before_address != 0x20be4 || previous.call_target != 0x41a68
        || previous.d0_word != 8 || previous.d1_word != 0x10 || graphics.display_byte_count != 0x7d00
        || !matches(0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || read(0x410d8, 4) != std::optional{graphics.display_base}
        || read(0x42086, 4) != std::optional<std::uint32_t>{0x22748})
        return reject("Deuteros title planar helper lacks its owned caller, code or display");
    const auto source = 0x422faU + 0x22748U + 4U + 8U * 12U;
    const auto offset = (previous.d1_word >> 8U) + (previous.d1_word & 0xffU) * 0x28U;
    const auto destination = static_cast<std::uint64_t>(graphics.display_base) + offset;
    if (offset + 15U * 0x28U + 3U > 0x1f40U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros title planar helper exceeds the display");
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) return reject("Deuteros title planar helper source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f")
        return reject("Deuteros title planar helper source differs from the admitted image");
    NativeRuntimeEffectBatch effects{"deuteros-title-planar-helper-"
        + std::to_string(previous.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = static_cast<std::uint32_t>(destination)
                    + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return reject("Deuteros title planar helper destination is unowned");
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    pixels[row * 12U + column * 4U + plane]});
            }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.source = source;
    result.checkpoint.destination = static_cast<std::uint32_t>(destination);
    result.checkpoint.copied_bytes = 192;
    result.checkpoint.eon_copied = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
