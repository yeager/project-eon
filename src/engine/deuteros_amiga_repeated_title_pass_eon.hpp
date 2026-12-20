#pragma once

#include "engine/deuteros_amiga_post_copy_return_eon.hpp"

namespace eon {

struct DeuterosAmigaRepeatedTitlePassEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t helper_calls = 0, copied_bytes = 0, stop_before_address = 0x40536;
    std::uint16_t d5_word = 0, d6_word = 0xffff, d7_word = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaRepeatedTitlePassEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaRepeatedTitlePassEonCheckpoint checkpoint;
};

// $40530 repeats the already admitted $20ba8 pass. The intervening
// descriptor writes a different display rectangle and leaves its inputs
// unchanged. Recheck those inputs and every live source before replaying.
[[nodiscard]] inline DeuterosAmigaRepeatedTitlePassEonResult
advance_deuteros_amiga_repeated_title_pass(
    const DeuterosAmigaPostCopyReturnEonCheckpoint& previous,
    const DeuterosAmigaTitlePlanarLoopEonCheckpoint& first_pass,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaRepeatedTitlePassEonResult result;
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
    if (!previous.eon_returned || !first_pass.eon_completed || !previous.generation
        || previous.generation != first_pass.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x40530 || previous.return_address != 0x40530
        || first_pass.helper_calls != 7 || first_pass.d5_word != 0xf8
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(0x1301a, 4) != std::optional<std::uint32_t>{0x13008}
        || read(0x13008, 2) != std::optional<std::uint32_t>{0x71}
        || read(0x202bc, 2) != std::optional<std::uint32_t>{0}
        || read(0x410d8, 4) != std::optional{graphics.display_base}
        || read(0x42086, 4) != std::optional<std::uint32_t>{0x22748}
        || !matches(0x40530, 6, "8a7c8b9593ae8d101806072aafa8cc8aa91a34dd4802e67af4fd16f3dc56c362")
        || !matches(0x20ba8, 0x52, "12ad8463a7bf98cca7f6e7c4acedcb1c5372b1cf5a65730980474e5e1aa10c90")
        || !matches(0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
        || !matches(0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"))
        return reject("Deuteros repeated title pass lacks its owned caller or state");
    constexpr std::array<std::string_view, 8> hashes{{
        "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f",
        "2692d91c27b1d409a4448fbd91949e26dfc639c19541199beb4662ffdafda26b",
        "a29b60c59bff4930a7157725a50d57d499631982e84c481163dc6a8ca15032f1",
        "abf64cce7db32b17986c7dda91340e6fa9e9f9a8d0c8557831d673534594dbcb",
        "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
        "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a",
        "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967",
        "ebec9556a4a92c8b29d2729c489ef9d47d4d9e8b8a7739164b600686ec4bdc9e"}};
    const auto pairs = memory.read_linear_range(0x20a14, 32);
    if (!pairs) return reject("Deuteros repeated title table is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-repeated-title-pass-"
        + std::to_string(previous.generation), true, {}};
    std::uint16_t d7 = 0x71, d5 = 0;
    for (std::uint32_t iteration = 0; iteration < 8; ++iteration) {
        const auto d6 = 7U - iteration;
        const bool carry = (d7 & 1U) != 0;
        d7 = static_cast<std::uint16_t>((d7 & 0xff00U) | ((d7 & 0xffU) >> 1U));
        d5 = static_cast<std::uint16_t>((d5 & 0xff00U) | ((d5 - 1U) & 0xffU));
        if (!(d5 & 0xffU)) return reject("Deuteros repeated title counter outcome is unsupported");
        const auto index = iteration * 4U;
        const auto table_d0 = (std::uint32_t{(*pairs)[index]} << 8U) | (*pairs)[index + 1U];
        const auto d1 = (std::uint32_t{(*pairs)[index + 2U]} << 8U) | (*pairs)[index + 3U];
        const auto d0 = carry ? table_d0 : 0x4fU - d6;
        if (d0 > 0xffU) return reject("Deuteros repeated title source index changed");
        const auto source = 0x422faU + 0x22748U + 4U + (d0 / 9U) * 0x700U + (d0 % 9U) * 12U;
        const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
        if (offset + 15U * 0x28U + 3U > 0x1f40U)
            return reject("Deuteros repeated title destination exceeds display");
        std::vector<std::uint8_t> pixels;
        pixels.reserve(192);
        for (std::uint32_t row = 0; row < 16; ++row) {
            const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
            if (!bytes) return reject("Deuteros repeated title source is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
        if (to_hex(sha256(pixels)) != hashes[iteration])
            return reject("Deuteros repeated title source changed");
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = graphics.display_base + offset
                        + row * 0x28U + column + plane * 0x1f40U;
                    const auto byte = pixels[row * 12U + column * 4U + plane];
                    if (memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address})
                        != std::optional{byte})
                        return reject("Deuteros repeated title first-pass display changed");
                    effects.effects.push_back({effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, byte});
                }
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.helper_calls = 8;
    result.checkpoint.copied_bytes = 1536;
    result.checkpoint.d5_word = d5;
    result.checkpoint.d7_word = d7;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
