#pragma once

#include "engine/deuteros_amiga_changed_mode_stream_eon.hpp"
#include <algorithm>

namespace eon {

struct DeuterosAmigaTrainingPackedTextEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t position = 0, cursor_after = 0, continuation_cursor = 0;
    std::uint32_t source_offset = 0, source_size = 0, stop_before_address = 0, next_index = 0;
    std::string_view text_key;
    bool eon_rendered = false, original_execution_observed = false;
};

// $1ff08 decodes the same source-backed Erde label after the Training
// changed-mode clear. The source bytes and their presentation key remain separate.
[[nodiscard]] inline DeuterosAmigaTrainingPackedTextEonResult
advance_deuteros_amiga_training_packed_text(const DeuterosAmigaChangedModeStreamEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingPackedTextEonResult result;
    const auto value = read(memory, 0x1be88, 4), detail = read(memory, 0x1be8c, 4);
    const bool moon = value == 0x80000001U;
    const std::uint32_t source = moon ? 0x1e9deU : 0x1e9daU;
    const std::uint32_t snapshot = source;
    const std::uint32_t source_size = moon ? 3U : 4U;
    if (!previous.accepted || !previous.eon_rendered || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x1ff08 || previous.blank_count != 18
        || (value != 0x80000000U && !moon) || !detail || *detail < 0xf0 || *detail > 0xf2
        || read(memory, 0x1be86, 1) != 1 || read(memory, 0x1f974, 4) != previous.cursor
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || previous.cursor < graphics.display_base
        || !matches(memory, 0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022")
        || !matches(memory, 0x20b18, 8, "ee6c73eb3c47b640ec1a3a07609d87f9be00392da778e8a0d4554ade34216b97")
        || !matches(memory, 0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771")
        || !(moon
            ? matches(memory, snapshot, source_size, "375dbf72e359a6cde19cb4dc60a806aae2ec4dda4e6764ae3db7f411fd7f7be4")
            : matches(memory, source, source_size, "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be"))
        || !matches(memory, 0x2ba98, 4, "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read(memory, 0x1c486, 2) != 0x034f
        || !matches(memory, 0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")) {
        result.error = "Deuteros Training packed text lacks its owned source or renderer";
        return result;
    }
    const auto entry = read(memory, moon ? 0x1e884 : 0x1e882, 2);
    if (!entry || static_cast<std::int64_t>(0x1e882) + static_cast<std::int16_t>(*entry) != source
        || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*read(memory, 0x1c486, 2)) != 0x1c7d1) {
        result.error = "Deuteros Training packed text has an unsupported table entry"; return result;
    }
    const auto packed = memory.read_linear_range(snapshot, source_size);
    const auto primary = memory.read_linear_range(0x1fede, 16), alternate = memory.read_linear_range(0x1feee, 16);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8), bg = memory.read_linear_range(0x1f8ec, 8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    if (!packed || !primary || !alternate || !font || !bg || !fg) {
        result.error = "Deuteros Training packed text inputs are unowned"; return result;
    }
    std::array<std::uint8_t, 5> glyphs{};
    std::size_t count = 0;
    bool swapped = false, ended = false;
    for (const auto byte : *packed) {
        for (const auto nibble : {static_cast<unsigned>(byte >> 4U), static_cast<unsigned>(byte & 15U)}) {
            if (!nibble) { ended = true; break; }
            if (nibble == 1) { swapped = !swapped; continue; }
            if (count >= 4) { result.error = "Deuteros Training packed text exceeds its bound"; return result; }
            const auto glyph = (swapped ? *alternate : *primary)[nibble];
            if (glyph < 0x40 || glyph > 0x7e) {
                result.error = "Deuteros Training packed glyph is unsupported"; return result;
            }
            glyphs[count] = static_cast<std::uint8_t>(glyph - (count == 0 ? 0x20U : 0U));
            ++count;
        }
        if (ended) break;
    }
    const std::array<std::uint8_t, 4> expected = moon
        ? std::array<std::uint8_t, 4>{'M', 'o', 'n', 'd'}
        : std::array<std::uint8_t, 4>{'E', 'r', 'd', 'e'};
    if (!ended || count != 4 || !std::equal(expected.begin(), expected.end(), glyphs.begin())) {
        result.error = "Deuteros Training packed label differs"; return result;
    }
    glyphs[4] = 0x20;
    const auto offset = previous.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + glyphs.size() > 0x28U || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros Training packed text exceeds the owned display"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-training-packed-text-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    for (std::uint32_t x = 0; x < glyphs.size(); ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros Training packed pixels are unowned"; return result;
                }
                const auto bits = (*font)[(static_cast<std::size_t>(glyphs[x]) - 0x20U) * 8U + y];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>(pixel)});
            }
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, previous.cursor + 5U});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.position = previous.cursor; result.cursor_after = previous.cursor + 4U;
    result.continuation_cursor = previous.cursor + 5U; result.source_offset = moon ? 98780 : 98776;
    result.source_size = source_size;
    result.text_key = moon ? "deuteros.amiga.title.moon" : "deuteros.amiga.title.earth";
    result.stop_before_address = 0x1fb9a;
    result.next_index = *detail; result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
