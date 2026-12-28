#pragma once

#include "engine/deuteros_amiga_callback_action_return_eon.hpp"
#include <tuple>

namespace eon {

struct DeuterosAmigaActionPackedTextEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t position = 0, cursor_after = 0, continuation_cursor = 0;
    std::uint32_t glyph_count = 0, source_offset = 0, source_size = 0;
    std::uint32_t stop_before_address = 0, next_index = 0;
    std::string_view text_key;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaActionPackedTextEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionPackedTextEonCheckpoint checkpoint;
};

// The high-bit mode value selects a packed string at $1ff08. The local
// caller then dispatches index 2, which contains a space and terminator.
namespace deuteros_action_packed_text_detail {
[[nodiscard]] inline DeuterosAmigaActionPackedTextEonResult
advance(const DeuterosAmigaActionReturnEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::uint32_t expected_mode, bool source_cleared_by_news = false) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionPackedTextEonResult result;
    const bool french = read(memory, 0x1c5da, 2) == 0x0d0c;
    const auto packed_hash = french
        ? "b24bec2147aa0f14b4d0b6f4f10072f5051e84e9425c51f1dc07aed094e79fd0"
        : "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be";
    const auto value = read(memory, 0x1be88, 4);
    const auto detail = read(memory, 0x1be8c, 4);
    if ((french && expected_mode != 1)
        || (expected_mode != 1 && expected_mode != 9) || source_cleared_by_news != (expected_mode == 9)
        || !previous.eon_applied || !previous.generation || !previous.host_event_count
        || previous.generation != graphics.generation || previous.stop_before_address != 0x1ff08
        || !value || *value != 0x80000000U || !detail || *detail < 0xf0 || *detail > 0xf2
        || read(memory, 0x1be86, 1) != expected_mode || read(memory, 0x1f974, 4) != previous.cursor
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || graphics.display_byte_count != 0x7d00 || previous.cursor < graphics.display_base
        || !matches(memory, 0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022")
        || !matches(memory, 0x20b18, 8, "ee6c73eb3c47b640ec1a3a07609d87f9be00392da778e8a0d4554ade34216b97")
        || !matches(memory, 0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771")
        || !matches(memory, 0x1e9da, 4, packed_hash)
        || !matches(memory, 0x2ba98, 4, source_cleared_by_news
            ? "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"
            : "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read(memory, 0x1c486, 2) != 0x034f
        || !matches(memory, 0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")) {
        result.error = "Deuteros packed action text lacks its owned source or renderer";
        // Keep the rejection actionable without exposing original bytes.
        const auto describe = [](const std::optional<std::uint32_t> v) {
            return v ? std::to_string(*v) : std::string("unowned");
        };
        result.error += " mode=" + describe(read(memory, 0x1be86, 1))
            + " value=" + describe(value) + " detail=" + describe(detail)
            + " cursor=" + describe(read(memory, 0x1f974, 4))
            + " expected_cursor=" + std::to_string(previous.cursor);
        for (const auto& [address, size, hash] : {
            std::tuple<std::uint32_t, std::size_t, std::string_view>{0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771"},
            {0x1e9da, 4, "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be"},
            {0x2ba98, 4, source_cleared_by_news
                ? "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"
                : "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be"},
            {0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"},
            {0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82"},
            {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
            {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"},
            {0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4"}}) {
            if (matches(memory, address, size, hash)) continue;
            const auto bytes = memory.read_linear_range(address, size);
            result.error += " hash=" + std::to_string(address) + ":"
                + (bytes ? to_hex(sha256(*bytes)) : std::string("unowned"));
        }
        return result;
    }
    if (static_cast<std::int64_t>(0x1e882) + static_cast<std::int16_t>(*read(memory, 0x1e882, 2)) != 0x1e9da
        || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*read(memory, 0x1c486, 2)) != 0x1c7d1) {
        result.error = "Deuteros packed action text has an unsupported table entry";
        return result;
    }
    const auto packed = memory.read_linear_range(0x1e9da, 4);
    const auto primary = memory.read_linear_range(0x1fede, 16);
    const auto alternate = memory.read_linear_range(0x1feee, 16);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    if (!packed || !primary || !alternate || !font || !bg || !fg) {
        result.error = "Deuteros packed action text inputs are unowned"; return result;
    }
    std::array<std::uint8_t, 6> glyphs{};
    std::size_t count = 0;
    bool swapped = false, ended = false;
    for (const auto byte : *packed) {
        for (const auto nibble : {static_cast<unsigned>(byte >> 4U), static_cast<unsigned>(byte & 15U)}) {
            if (!nibble) { ended = true; break; }
            if (nibble == 1) { swapped = !swapped; continue; }
            if (count >= (french ? 5U : 4U)) { result.error = "Deuteros packed action text exceeds its bound"; return result; }
            const auto glyph = (swapped ? *alternate : *primary)[nibble];
            // The first glyph takes the subtract-$20 path at $1ff46.
            if (glyph < 0x40 || glyph > 0x7e) {
                result.error = "Deuteros packed action glyph is unsupported"; return result;
            }
            glyphs[count] = static_cast<std::uint8_t>(glyph - (count == 0 ? 0x20U : 0U));
            ++count;
        }
        if (ended) break;
    }
    const std::string_view expected = french ? "Terre" : "Erde";
    if (!ended || count != expected.size()
        || !std::equal(expected.begin(), expected.end(), glyphs.begin())) {
        result.error = "Deuteros packed action text does not match the admitted label"; return result;
    }
    glyphs[count] = 0x20;
    const auto glyph_size = count + 1U;
    const auto offset = previous.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + glyph_size > 0x28U
        || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros packed action text exceeds the owned display"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-action-packed-text-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {}};
    for (std::uint32_t x = 0; x < glyph_size; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros packed action pixels are unowned"; return result;
                }
                const auto bits = (*font)[(static_cast<std::size_t>(glyphs[x]) - 0x20U) * 8U + y];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    static_cast<std::uint32_t>(pixel)});
            }
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, previous.cursor + static_cast<std::uint32_t>(glyph_size)});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.host_event_count = previous.host_event_count;
    out.position = previous.cursor; out.cursor_after = previous.cursor + static_cast<std::uint32_t>(count);
    out.continuation_cursor = previous.cursor + static_cast<std::uint32_t>(glyph_size);
    out.glyph_count = static_cast<std::uint32_t>(count); out.source_offset = french ? 0x15958U : 98776U; out.source_size = 4;
    out.text_key = french ? "deuteros.amiga.title.earth-french" : "deuteros.amiga.title.earth";
    out.stop_before_address = 0x1fb9a; out.next_index = *detail;
    out.eon_rendered = true; result.accepted = true;
    return result;
}
} // namespace deuteros_action_packed_text_detail

[[nodiscard]] inline DeuterosAmigaActionPackedTextEonResult
advance_deuteros_amiga_action_packed_text(const DeuterosAmigaActionReturnEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_action_packed_text_detail::advance(previous, graphics, memory, 1);
}

} // namespace eon
