#pragma once

#include "engine/deuteros_amiga_production_status_indexed_first_glyph_render_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusIndexedWordReturnEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t cursor_after = 0, stream_next = 0, stop_before_address = 0;
    std::string_view text_key;
};

// Continue the admitted English packed word through the three remaining
// glyph calls. Stop before the parser restores its saved registers.
[[nodiscard]] inline DeuterosAmigaProductionStatusIndexedWordReturnEon
advance_deuteros_amiga_production_status_indexed_word_return(
    const DeuterosAmigaProductionStatusIndexedFirstGlyphRenderEon& first,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusIndexedWordReturnEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!first.accepted || !first.eon_rendered || first.original_execution_observed
        || !first.generation || first.generation != graphics.generation || !first.selection_sequence
        || !first.host_event_count || first.return_address != 0x1ff54 || first.stop_before_address != 0x1ff54
        || read(memory, 0x1f974, 4) != first.cursor_after || read(memory, 0x1c5da, 2) != 0x0c33
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19dc6, 2) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || !matches(memory, 0x1ff54, 0x76, "d104c936a23e5831684ef398a8fa60c9cc0344899ca29839c2f5dde66c6ba384")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x40cbc, 3, "72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Production indexed word lacks its owned continuation");
    if (first.cursor_after < graphics.display_base) return reject("Deuteros Production word cursor is unowned");
    const auto offset = first.cursor_after - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + 3U > 0x28U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Production word exceeds the display");
    const auto packed = memory.read_linear_range(0x40cbc, 3);
    const auto table = memory.read_linear_range(0x1fede, 16);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!packed || !table || !font || !fg || !bg) return reject("Deuteros Production word inputs are unowned");
    // $1ff9c consumes the low nibble, $1ff7c the next high nibble,
    // and $1ff9c the final low nibble. A zero high nibble ends the stream.
    const std::uint8_t glyphs[] = {
        (*table)[(*packed)[0] & 15U], (*table)[(*packed)[1] >> 4U], (*table)[(*packed)[1] & 15U]};
    if (glyphs[0] != 'o' || glyphs[1] != 'n' || glyphs[2] != 'e' || (*packed)[2] >> 4U != 0)
        return reject("Deuteros Production word glyphs differ");
    NativeRuntimeEffectBatch effects{"deuteros-production-indexed-word-" + std::to_string(first.generation)
        + "-" + std::to_string(first.host_event_count), true, {}};
    using Width = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t address, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t column = 0; column < 3; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = first.cursor_after + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) return reject("Deuteros Production word destination is unowned");
                const auto bits = (*font)[(glyphs[column] - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, Width::byte, static_cast<std::uint32_t>(pixel));
            }
    add(0x1f974, Width::longword, first.cursor_after + 3U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = first.generation; result.selection_sequence = first.selection_sequence;
    result.host_event_count = first.host_event_count; result.cursor_after = first.cursor_after + 3U;
    result.stream_next = 0x40cbe; result.stop_before_address = 0x1ffc0;
    result.text_key = "deuteros.amiga.production.status-none";
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
