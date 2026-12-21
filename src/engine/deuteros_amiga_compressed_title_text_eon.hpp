#pragma once

#include "engine/deuteros_amiga_post_initializer_command_eon.hpp"

namespace eon {

struct DeuterosAmigaCompressedTitleTextEonCheckpoint {
    std::uint64_t generation = 0;
    std::size_t render_revision = 0;
    std::uint32_t source = 0, position = 0, cursor_after = 0, stop_before_address = 0x20e80;
    std::string text_key, original_text;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaCompressedTitleTextEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCompressedTitleTextEonCheckpoint checkpoint;
};

// Decode the bounded nibble stream selected by $a0. The dictionary, font,
// masks, destination and caller are all read from the live owned image.
[[nodiscard]] inline DeuterosAmigaCompressedTitleTextEonResult
advance_deuteros_amiga_compressed_title_text(
    const DeuterosAmigaPostInitializerCommandEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaCompressedTitleTextEonResult result;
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
    if (!previous.eon_rendered || !previous.generation || previous.generation != graphics.generation
        || previous.next_d0 != 0xa0 || previous.stop_before_address != 0x20e7a
        || graphics.display_byte_count != 0x7d00
        || !matches(0x20e70, 16, "d848f036b2fda92be7dd628831da3597970204ababf003f782a7d4f55a8944a5")
        || !matches(0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022")
        || !matches(0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(0x1f46e, 768, "97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
        || !matches(0x1fc22, 122, "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89")
        || !matches(0x1f94c, 8, "5981693c8df83eea16da42a0f748facb299546688544a0c2887ed5ffbf086e86")
        || !matches(0x1f8ec, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || read(0x1f970, 4) != std::optional<std::uint32_t>{0x1f8ec}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f94c}
        || read(0x1f974, 4) != std::optional{previous.position}
        || read(0x1f168, 4) != std::optional{graphics.display_base})
        return reject("Deuteros compressed title text lacks owned source or renderer state");
    const auto displacement = read(0x1e9c2, 2);
    const auto expected_displacement = previous.stream == 0x1d6b7 ? 0x437U
        : previous.stream == 0x1d7bb ? 0x433U
        : previous.stream == 0x1d807 ? 0x434U : 0U;
    if (!displacement || !expected_displacement || *displacement != expected_displacement)
        return reject("Deuteros compressed title table does not match the selected copy");
    const auto source_address = 0x1e882U + *displacement;
    if (!matches(source_address, 5,
            "8090d5d4a5801ab1dcc06e9a009cf4c37d15a85b0d6a2cd82e850464dd960557"))
        return reject("Deuteros compressed title source does not match the selected copy");
    const auto encoded = memory.read_linear_range(source_address, 5);
    const auto lower = memory.read_linear_range(0x1fede, 16);
    const auto upper = memory.read_linear_range(0x1feee, 16);
    if (!encoded || !lower || !upper) return reject("Deuteros compressed title text is unavailable");
    bool alternate = false, terminated = false;
    std::string text;
    for (std::size_t i = 0; i < encoded->size() * 2U; ++i) {
        const auto nibble = static_cast<unsigned>((i & 1U) ? (*encoded)[i / 2U] & 15U
            : (*encoded)[i / 2U] >> 4U);
        if (!nibble) { terminated = true; break; }
        if (nibble == 1) { alternate = !alternate; continue; }
        const auto value = (alternate ? *upper : *lower)[nibble];
        if (value != 0x20 && (value < 0x40 || value > 0x7f))
            return reject("Deuteros compressed title glyph is unsupported");
        text.push_back(value == 0x20 ? ' ' : static_cast<char>(value - 0x20));
    }
    if (!terminated || text != "THE SUN")
        return reject("Deuteros compressed title text has no admitted localization key");
    const auto base = graphics.display_base;
    if (previous.position < base || previous.position - base >= 0x1f40U)
        return reject("Deuteros compressed title cursor is outside plane zero");
    const auto offset = previous.position - base;
    if (offset % 0x28U + text.size() > 0x28U || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros compressed title text exceeds the display");
    const auto foreground = memory.read_linear_range(0x1f94c, 8);
    const auto background = memory.read_linear_range(0x1f8ec, 8);
    if (!foreground || !background) return reject("Deuteros title text masks are unavailable");
    NativeRuntimeEffectBatch effects{"deuteros-compressed-title-text-"
        + std::to_string(previous.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::size_t column = 0; column < text.size(); ++column) {
        const auto glyph = memory.read_linear_range(
            0x1f46eU + (static_cast<unsigned char>(text[column]) - 0x20U) * 8U, 8);
        if (!glyph) return reject("Deuteros title glyph is unavailable");
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.position + static_cast<std::uint32_t>(column)
                    + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return reject("Deuteros title glyph destination is unowned");
                const auto bits = (*glyph)[row];
                const auto value = static_cast<std::uint8_t>(
                    (static_cast<std::uint8_t>(~bits) & (*background)[plane * 2U + 1U])
                    | (bits & (*foreground)[plane * 2U + 1U]));
                add(address, MemoryTransferElementWidth::byte, value);
            }
    }
    const auto after = previous.position + static_cast<std::uint32_t>(text.size());
    add(0x1f974, MemoryTransferElementWidth::longword, after);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.render_revision = next.revision();
    result.checkpoint.source = source_address;
    result.checkpoint.position = previous.position;
    result.checkpoint.cursor_after = after;
    result.checkpoint.text_key = "deuteros.amiga.title.the-sun";
    result.checkpoint.original_text = std::move(text);
    result.checkpoint.eon_rendered = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
