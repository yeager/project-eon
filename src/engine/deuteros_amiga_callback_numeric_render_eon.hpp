#pragma once

#include "engine/deuteros_amiga_callback_numeric_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackNumericRenderEonCheckpoint {
    std::uint64_t generation = 0;
    std::array<std::uint8_t, 3> glyphs{};
    std::uint32_t cursor_after = 0, return_address = 0x22c2a;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackNumericRenderEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackNumericRenderEonCheckpoint checkpoint;
};

// Render the three decimal digits of the admitted local formatter. The
// caller's saved longs remain in the preceding checkpoint.
[[nodiscard]] inline DeuterosAmigaCallbackNumericRenderEonResult
advance_deuteros_amiga_callback_numeric_render(
    const DeuterosAmigaCallbackNumericEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackNumericRenderEonResult result;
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
    if (!previous.eon_prepared || !previous.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x22c24 || previous.call_target != 0x1fe7a || previous.d0 > 999
        || !matches(0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(0x22c24, 6, "da1701467c45b76f0c4ddd39c7f77a44b4ea18c2f535c9aa174c3f3f72b9af16")
        || read(0x1fe54, 1) != std::optional<std::uint32_t>{1}
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}
        || read(0x1f970, 4) != std::optional<std::uint32_t>{0x1f8ec}
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) {
        result.error = "Deuteros callback numeric renderer lacks its owned format or glyph state";
        return result;
    }
    const auto cursor = read(0x1f974, 4);
    if (!cursor || *cursor < graphics.display_base) {
        result.error = "Deuteros callback numeric cursor is unowned";
        return result;
    }
    const auto offset = *cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + 3U > 0x28U || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros callback numeric glyphs exceed the owned display";
        return result;
    }
    result.checkpoint.glyphs = {
        static_cast<std::uint8_t>('0' + previous.d0 / 100U),
        static_cast<std::uint8_t>('0' + (previous.d0 / 10U) % 10U),
        static_cast<std::uint8_t>('0' + previous.d0 % 10U)};
    NativeRuntimeEffectBatch effects{"deuteros-callback-numeric-render-" + std::to_string(previous.generation) + std::string(scope),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t column = 0; column < 3; ++column) {
        const auto font = memory.read_linear_range(
            0x1f46eU + (result.checkpoint.glyphs[column] - 0x20U) * 8U, 8);
        if (!font) { result.error = "Deuteros callback numeric font is unowned"; return result; }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = *cursor + column + row * 0x28U + plane * 0x1f40U;
                const auto background = read(0x1f8ecU + plane * 2U, 2);
                const auto foreground = read(0x1f964U + plane * 2U, 2);
                if (!background || !foreground || !memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros callback numeric pixels are unowned";
                    return result;
                }
                const auto bits = (*font)[row];
                const auto pixel = ((*background & 0xffU) & static_cast<std::uint8_t>(~bits))
                    | ((*foreground & 0xffU) & bits);
                add(address, MemoryTransferElementWidth::byte, pixel);
            }
    }
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, *cursor + 3U);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.cursor_after = *cursor + 3U;
    result.checkpoint.eon_rendered = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
