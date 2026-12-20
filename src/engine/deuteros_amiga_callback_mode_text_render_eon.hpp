#pragma once

#include "engine/deuteros_amiga_callback_mode_text_prefix_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackModeTextRenderEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t position = 0, cursor_after = 0, glyph_count = 0, source_offset = 0;
    std::string_view text_key;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackModeTextRenderEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackModeTextRenderEonCheckpoint checkpoint;
};

// Render only the hash-bound credit up to its terminator. The original
// planar font and mask tables determine the bytes; localization is separate.
[[nodiscard]] inline DeuterosAmigaCallbackModeTextRenderEonResult
advance_deuteros_amiga_callback_mode_text_render(
    const DeuterosAmigaCallbackModeTextPrefixEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackModeTextRenderEonResult result;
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
        for (const auto b : *bytes) value = (value << 8U) | b;
        return value;
    };
    const bool french = previous.stream_address == 0x1c7f2;
    const auto length = french ? 28U : 27U;
    if (!previous.eon_applied || !previous.generation || previous.generation != graphics.generation
        || (!french && previous.stream_address != 0x1c7ec)
        || previous.next_address != previous.stream_address + 7U || previous.source_size != length
        || previous.source_offset != (french ? 79735U : 90097U)
        || previous.text_key != (french ? "deuteros.amiga.title.credit-french" : "deuteros.amiga.title.credit-german")
        || !matches(previous.next_address, length, french
            ? "ba678a1601ea48d2c56d2d1d249dad673ee5d5d960705c509141296fb74b8cee"
            : "47fab72346c8962545edd2d15279bd0fc07eb48528c0ec0d6485f08350a6e08f")
        || !matches(0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read(previous.next_address + length, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}
        || read(0x1f970, 4) != std::optional<std::uint32_t>{0x1f8ec}
        || read(0x1f974, 4) != std::optional{previous.cursor}
        || graphics.display_byte_count != 0x7d00 || previous.cursor < graphics.display_base) {
        result.error = "Deuteros title credit lacks owned glyph or display state"; return result;
    }
    const auto offset = previous.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + length > 0x28U || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros title credit exceeds its display row"; return result;
    }
    const auto text = memory.read_linear_range(previous.next_address, length);
    const auto background = memory.read_linear_range(0x1f8ec, 8);
    const auto foreground = memory.read_linear_range(0x1f964, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!text || !background || !foreground || !font) {
        result.error = "Deuteros title credit inputs are unowned"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-callback-mode-text-render-"
        + std::to_string(previous.generation), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto ch = (*text)[column];
        if (ch < 0x20 || ch > 0x7e) { result.error = "Deuteros title credit has an unsupported glyph"; return result; }
        for (std::uint32_t row = 0; row < 8; ++row) {
            const auto glyph = (*font)[(ch - 0x20U) * 8U + row];
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros title credit pixels are unowned"; return result;
                }
                const auto pixel = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~glyph))
                    | ((*foreground)[plane * 2U + 1U] & glyph);
                add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
            }
        }
    }
    add(0x1f974, MemoryTransferElementWidth::longword, previous.cursor + length);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.position = previous.cursor;
    result.checkpoint.cursor_after = previous.cursor + length;
    result.checkpoint.glyph_count = length;
    result.checkpoint.source_offset = previous.source_offset;
    result.checkpoint.text_key = previous.text_key;
    result.checkpoint.eon_rendered = true; result.accepted = true;
    return result;
}

} // namespace eon
