#pragma once

#include "engine/deuteros_amiga_title_planar_helper_eon.hpp"

namespace eon {

struct DeuterosAmigaTitlePlanarLoopEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t helper_calls = 0, copied_bytes = 0, stop_before_address = 0x20bf4, skipped_calls = 0;
    std::uint16_t d0_word = 0, d5_word = 0, d6_word = 0, d7_word = 0, initial_d5_word = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaTitlePlanarLoopEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitlePlanarLoopEonCheckpoint checkpoint;
};

// Complete the seven remaining iterations after the first owned planar
// helper. Each source is independently hash-bound in the live stage.
[[nodiscard]] inline DeuterosAmigaTitlePlanarLoopEonResult
advance_deuteros_amiga_title_planar_loop(
    const DeuterosAmigaPostTitleTextEonCheckpoint& caller,
    const DeuterosAmigaTitlePlanarHelperEonCheckpoint& first,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaTitlePlanarLoopEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!caller.eon_completed || !first.eon_copied || !caller.generation
        || caller.generation != first.generation || caller.generation != graphics.generation
        || caller.stop_before_address != 0x20be4 || caller.call_target != 0x41a68)
        return reject("Deuteros title planar loop caller is unowned");
    if (!(caller.d5_word & 0xffU) || caller.d6_word != 7 || caller.d7_word != 0x38) {
        result.error = "Deuteros title planar loop register state: d5=" + std::to_string(caller.d5_word)
            + " d6=" + std::to_string(caller.d6_word) + " d7=" + std::to_string(caller.d7_word);
        return result;
    }
    if (first.source != 0x64aa6 || first.destination != graphics.display_base + 0x280U
        || first.copied_bytes != 192 || first.stop_before_address != 0x20bea)
        return reject("Deuteros title planar loop first copy differs from its owned caller");
    if (graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros title planar loop display bounds changed");
    if (!matches(0x20ba8, 0x52, "12ad8463a7bf98cca7f6e7c4acedcb1c5372b1cf5a65730980474e5e1aa10c90")
        || !matches(0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
        || !matches(0x20e9c, 8, "4e531b78d8edf08d8951c3a8f8e33f0efffd302b0c2bd87764a3a4fca8633fa3")
        || !matches(0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || !matches(0x42086, 4, "ab399877f8e8c99dc72876599a963437387b5445a197d0b28e61f34072636678"))
        return reject("Deuteros title planar loop code differs from its owned source");
    const auto display_pointer = memory.read_linear_range(0x410d8, 4);
    std::uint32_t display_base = 0;
    if (display_pointer) for (const auto byte : *display_pointer) display_base = (display_base << 8U) | byte;
    if (!display_pointer || display_base != graphics.display_base)
        return reject("Deuteros title planar loop display pointer changed");
    // The first helper's output must still be present in the owned display.
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto source = memory.read_linear_range(first.source + row * 0x70U + column * 4U + plane, 1);
                const auto dest = memory.read_linear_range(first.destination + row * 0x28U + column + plane * 0x1f40U, 1);
                if (!source || !dest || (*source)[0] != (*dest)[0])
                    return reject("Deuteros title planar loop first copy changed");
            }
    constexpr std::array<std::string_view, 7> hashes{{
        "2692d91c27b1d409a4448fbd91949e26dfc639c19541199beb4662ffdafda26b",
        "a29b60c59bff4930a7157725a50d57d499631982e84c481163dc6a8ca15032f1",
        "abf64cce7db32b17986c7dda91340e6fa9e9f9a8d0c8557831d673534594dbcb",
        "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
        "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a",
        "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967",
        "ebec9556a4a92c8b29d2729c489ef9d47d4d9e8b8a7739164b600686ec4bdc9e"}};
    const auto pairs = memory.read_linear_range(0x20a14, 32);
    if (!pairs) return reject("Deuteros title planar loop table is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-title-planar-loop-"
        + std::to_string(caller.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    auto d7 = caller.d7_word;
    auto d5 = caller.d5_word;
    std::uint32_t calls = 0, skipped = 0;
    for (std::uint32_t iteration = 1; iteration < 8; ++iteration) {
        const auto d6 = 7U - iteration;
        const bool carry = (d7 & 1U) != 0;
        d7 = static_cast<std::uint16_t>((d7 & 0xff00U) | ((d7 & 0xffU) >> 1U));
        d5 = static_cast<std::uint16_t>((d5 & 0xff00U) | ((d5 - 1U) & 0xffU));
        // $20be2 skips the helper on carry and zero. On the other
        // branch $20bcc stores the counter before calling the helper.
        if ((d5 & 0xffU) == 0) {
            if (carry) { ++skipped; continue; }
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, d5});
        }
        const auto pair_index = iteration * 4U;
        const auto table_d0 = (std::uint32_t{(*pairs)[pair_index]} << 8U) | (*pairs)[pair_index + 1U];
        const auto d1 = (std::uint32_t{(*pairs)[pair_index + 2U]} << 8U) | (*pairs)[pair_index + 3U];
        const auto d0 = carry ? table_d0 : 0x4fU - d6;
        if (d0 > 0xffU) return reject("Deuteros title planar loop source index exceeds a byte");
        const auto source = 0x422faU + 0x22748U + 4U + (d0 / 9U) * 0x700U + (d0 % 9U) * 12U;
        const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
        if (offset + 15U * 0x28U + 3U > 0x1f40U)
            return reject("Deuteros title planar loop exceeds the display");
        std::vector<std::uint8_t> pixels;
        pixels.reserve(192);
        for (std::uint32_t row = 0; row < 16; ++row) {
            const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
            if (!bytes) return reject("Deuteros title planar loop source is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
        if (to_hex(sha256(pixels)) != hashes[iteration - 1U])
            return reject("Deuteros title planar loop source differs from the admitted image");
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = graphics.display_base + offset
                        + row * 0x28U + column + plane * 0x1f40U;
                    if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                        return reject("Deuteros title planar loop destination is unowned");
                    effects.effects.push_back({effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                        pixels[row * 12U + column * 4U + plane]});
                }
        ++calls;
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = caller.generation;
    result.checkpoint.helper_calls = calls;
    result.checkpoint.skipped_calls = skipped;
    result.checkpoint.copied_bytes = calls * 192U;
    result.checkpoint.initial_d5_word = caller.d5_word;
    result.checkpoint.d0_word = 0x0f; // MOVEQ at $20bf2.
    result.checkpoint.d5_word = d5;
    result.checkpoint.d6_word = 0xffff; // Final DBRA.
    result.checkpoint.d7_word = d7;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
