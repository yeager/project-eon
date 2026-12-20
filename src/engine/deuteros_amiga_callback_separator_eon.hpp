#pragma once

#include "engine/deuteros_amiga_callback_numeric_render_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackSeparatorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source_address = 0x22c30, source_file_offset = 0x7dc30;
    std::uint32_t cursor_before = 0, cursor_after = 0, return_address = 0x22c32;
    std::uint8_t original_glyph = 0;
    std::string_view text_key = "deuteros.amiga.title.numeric-separator";
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackSeparatorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackSeparatorEonCheckpoint checkpoint;
};

// $1f9a4 treats the return address as an inline command stream. The
// period and terminator are data, and execution resumes at $22c32.
[[nodiscard]] inline DeuterosAmigaCallbackSeparatorEonResult
advance_deuteros_amiga_callback_separator(
    const DeuterosAmigaCallbackNumericRenderEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackSeparatorEonResult result;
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
    if (!previous.eon_rendered || !previous.generation || previous.generation != graphics.generation
        || previous.return_address != 0x22c2a
        || !matches(0x22c2a, 8, "f30352ec6e686fcc0ce38aafe9fcd7df42f650d5a658eda7a5e2c1dad1640b9d")
        || !matches(0x1f9a4, 10, "47c80d7f0b7e2c4c53f91535f4ce6e090af48b681db25bfc9209676ce78bceed")
        || !matches(0x1fa06, 14, "9b1c344ca07261425e8bfc40b1bc8e55ea6052dd58c7e9bc772d3dac37865a9b")
        || !matches(0x1fabc, 10, "4bcd5f10715fb4049923012afc5b0ffa12a9194fde3f1fb335db41e1b50063e2")
        || !matches(0x22c30, 2, "075d3ddf5a3a826e13a92288e853bc4b2cb17fb05367ae865f401a4bb11f05ce")
        || !matches(0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}
        || read(0x1f970, 4) != std::optional<std::uint32_t>{0x1f8ec}
        || read(0x1f974, 4) != std::optional{previous.cursor_after}
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) {
        result.error = "Deuteros callback separator lacks its owned inline stream or glyph state";
        return result;
    }
    if (previous.cursor_after < graphics.display_base) {
        result.error = "Deuteros callback separator cursor is outside the display";
        return result;
    }
    const auto offset = previous.cursor_after - graphics.display_base;
    if (offset >= 0x1f40U || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros callback separator exceeds the owned display";
        return result;
    }
    const auto glyph = memory.read_linear_range(0x1f46eU + (0x2eU - 0x20U) * 8U, 8);
    if (!glyph) { result.error = "Deuteros callback separator font is unowned"; return result; }
    NativeRuntimeEffectBatch effects{"deuteros-callback-separator-" + std::to_string(previous.generation) + std::string(scope),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = previous.cursor_after + row * 0x28U + plane * 0x1f40U;
            const auto background = read(0x1f8ecU + plane * 2U, 2);
            const auto foreground = read(0x1f964U + plane * 2U, 2);
            if (!background || !foreground || !memory.read_linear_range(address, 1)) {
                result.error = "Deuteros callback separator pixels are unowned";
                return result;
            }
            const auto bits = (*glyph)[row];
            const auto pixel = ((*background & 0xffU) & static_cast<std::uint8_t>(~bits))
                | ((*foreground & 0xffU) & bits);
            add(address, MemoryTransferElementWidth::byte, pixel);
        }
    add(0x1f974, MemoryTransferElementWidth::longword, previous.cursor_after + 1U);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.original_glyph = 0x2e;
    result.checkpoint.cursor_before = previous.cursor_after;
    result.checkpoint.cursor_after = previous.cursor_after + 1U;
    result.checkpoint.eon_rendered = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
