#pragma once

#include "engine/deuteros_amiga_callback_second_field_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackSecondRenderEonCheckpoint {
    std::uint64_t generation = 0;
    std::array<std::uint8_t, 2> glyphs{};
    std::uint32_t cursor_after = 0, return_address = 0x22c4c;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackSecondRenderEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackSecondRenderEonCheckpoint checkpoint;
};

[[nodiscard]] inline DeuterosAmigaCallbackSecondRenderEonResult
advance_deuteros_amiga_callback_second_render(
    const DeuterosAmigaCallbackSecondFieldEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackSecondRenderEonResult result;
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
        || previous.stop_before_address != 0x22c46 || previous.value > 99
        || !matches(0x1fe88, 0x20, "e2030ef525ebbe263034714963770e7ee9a74cb849f0b5df532c69f579c3d4c0")
        || !matches(0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read(0x1fe54, 1) != std::optional<std::uint32_t>{1}
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}
        || read(0x1f970, 4) != std::optional<std::uint32_t>{0x1f8ec}
        || read(0x1f974, 4) != std::optional{previous.cursor}
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || previous.cursor < graphics.display_base) {
        result.error = "Deuteros callback second renderer lacks its owned format or glyph state";
        return result;
    }
    const auto offset = previous.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + 2U > 0x28U || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros callback second glyphs exceed the owned display";
        return result;
    }
    result.checkpoint.glyphs = {static_cast<std::uint8_t>('0' + previous.value / 10U),
        static_cast<std::uint8_t>('0' + previous.value % 10U)};
    NativeRuntimeEffectBatch effects{"deuteros-callback-second-render-" + std::to_string(previous.generation) + std::string(scope),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t column = 0; column < 2; ++column) {
        const auto font = memory.read_linear_range(
            0x1f46eU + (result.checkpoint.glyphs[column] - 0x20U) * 8U, 8);
        if (!font) { result.error = "Deuteros callback second font is unowned"; return result; }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + column + row * 0x28U + plane * 0x1f40U;
                const auto background = read(0x1f8ecU + plane * 2U, 2);
                const auto foreground = read(0x1f964U + plane * 2U, 2);
                if (!background || !foreground || !memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros callback second pixels are unowned";
                    return result;
                }
                const auto bits = (*font)[row];
                const auto pixel = ((*background & 0xffU) & static_cast<std::uint8_t>(~bits))
                    | ((*foreground & 0xffU) & bits);
                add(address, MemoryTransferElementWidth::byte, pixel);
            }
    }
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, previous.cursor + 2U);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.cursor_after = previous.cursor + 2U;
    result.checkpoint.eon_rendered = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
