#pragma once

#include "engine/deuteros_amiga_callback_second_render_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackThirdFieldEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t cursor = 0, cursor_after = 0, display_offset = 0, return_address = 0x22c5c;
    std::uint16_t position_word = 0, value = 0;
    std::array<std::uint8_t, 4> glyphs{};
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackThirdFieldEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackThirdFieldEonCheckpoint checkpoint;
};

// The third position consumes the first saved long. This bounded route
// admits a nonzero thousands digit followed by the three-digit formatter.
[[nodiscard]] inline DeuterosAmigaCallbackThirdFieldEonResult
advance_deuteros_amiga_callback_third_field(
    const DeuterosAmigaCallbackSecondRenderEonCheckpoint& previous,
    const DeuterosAmigaCallbackNumericEonCheckpoint& numeric,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackThirdFieldEonResult result;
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
    if (!previous.eon_rendered || !numeric.eon_prepared || !previous.generation
        || previous.generation != numeric.generation || previous.generation != graphics.generation
        || previous.return_address != 0x22c4c
        || !matches(0x22c4c, 0x12, "f0dc7a51aaa53769773e43f4138cf5e93811ff35dc0e547a50cee3c7093e4f17")
        || !matches(0x22bb2, 2, "bf37c3988f6d7c368fa7111364f5b65ca037fac7db1c4b8fd730bf58265083ea")
        || !matches(0x1fe6c, 0x12, "9a6f5df7cc0317ce65d7f4fd9f178bbe4ec4c6028d7e40268dae3704ac901208")
        || !matches(0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read(0x1fe54, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}
        || read(0x1f970, 4) != std::optional<std::uint32_t>{0x1f8ec}
        || read(0x1f974, 4) != std::optional{previous.cursor_after}
        || !read(0x1faec, 2) || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) {
        result.error = "Deuteros callback third field lacks its owned caller, format or glyph state";
        return result;
    }
    const auto word = read(0x22bb2, 2);
    const auto value = numeric.first_saved_long & 0xffffU;
    if (!word || value < 1000U || value > 9999U) {
        result.error = "Deuteros callback third field requires a four-digit value";
        return result;
    }
    const auto offset = std::min(*word & 0xffU, 0x30U) * 4U * 0x28U + (*word >> 8U);
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (offset >= 0x1f40U || offset % 0x28U + 4U > 0x28U || offset / 0x28U + 8U > 200U
        || cursor != graphics.display_base + offset) {
        result.error = "Deuteros callback third field exceeds the owned display";
        return result;
    }
    auto digits = value;
    for (std::size_t index = 4; index-- > 0;) {
        result.checkpoint.glyphs[index] = static_cast<std::uint8_t>('0' + digits % 10U);
        digits /= 10U;
    }
    NativeRuntimeEffectBatch effects{"deuteros-callback-third-field-" + std::to_string(previous.generation) + std::string(scope),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value_to_write) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value_to_write});
    };
    add(0x1faec, MemoryTransferElementWidth::word, *word);
    for (std::uint32_t column = 0; column < 4; ++column) {
        const auto font = memory.read_linear_range(
            0x1f46eU + (result.checkpoint.glyphs[column] - 0x20U) * 8U, 8);
        if (!font) { result.error = "Deuteros callback third font is unowned"; return result; }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + column + row * 0x28U + plane * 0x1f40U;
                const auto bg = read(0x1f8ecU + plane * 2U, 2), fg = read(0x1f964U + plane * 2U, 2);
                if (!bg || !fg || !memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros callback third pixels are unowned";
                    return result;
                }
                const auto bits = (*font)[row];
                add(address, MemoryTransferElementWidth::byte,
                    ((*bg & 0xffU) & static_cast<std::uint8_t>(~bits)) | ((*fg & 0xffU) & bits));
            }
    }
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor + 4U);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.position_word = static_cast<std::uint16_t>(*word);
    result.checkpoint.value = static_cast<std::uint16_t>(value);
    result.checkpoint.cursor = cursor;
    result.checkpoint.cursor_after = cursor + 4U;
    result.checkpoint.display_offset = offset;
    result.checkpoint.eon_rendered = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
