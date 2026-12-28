#pragma once

#include "engine/deuteros_amiga_shuttle_display_stream_eon.hpp"

namespace eon {

struct DeuterosShuttlePlanetTextEon {
    std::uint32_t stop_before = 0, index = 0, source_offset = 0;
    std::string_view text_key;
    std::uint32_t source_size = 0, position = 0, glyph_count = 0;
};

// $1ff08 selects the packed planet name with D0.b. Admit the Earth entry
// while the other names lack corresponding localized source records.
[[nodiscard]] inline std::optional<DeuterosShuttlePlanetTextEon>
advance_shuttle_planet_text_eon(const DeuterosShuttleDisplayDispatchEon& dispatch,
    std::uint32_t display_base, NativeRuntimeMemory& memory, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0x0c33, fr = language == 0x0d0c, de = language == 0x0d22;
    const auto expected = en ? "bd4971c53e6d56e2f85e7147bb6d02360c0b018d6862a6e46c2c787ba273c0d5"
        : fr ? "b24bec2147aa0f14b4d0b6f4f10072f5051e84e9425c51f1dc07aed094e79fd0"
        : "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be";
    if (identity.empty() || !dispatch.accepted || !dispatch.changed || dispatch.next != 0x20ae2
        || dispatch.value != 0x80000000U || dispatch.detail != 0x13 || !(en || fr || de)
        || read(memory, 0x1be86, 1) != 2 || read(memory, 0x1be88, 4) != dispatch.value
        || read(memory, 0x1be8c, 4) != dispatch.detail || read(memory, 0x1f168, 4) != display_base
        || !display_base || display_base > 0x1000000U - 0x7d00U
        || (display_base < 0x2ccc0U && display_base + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f974, 4) == std::nullopt
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || !matches(memory, 0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022")
        || !matches(memory, 0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771")
        || !matches(memory, 0x1e9da, 4, expected)
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x20ae2, 0x1e, "d8b9a2decabbc77a49b6f956dbe87569bac1fe3575252b9993a66592f980e000"))
        return std::nullopt;
    const auto cursor = *read(memory, 0x1f974, 4);
    if (cursor < display_base || cursor - display_base >= 0x1f40U) return std::nullopt;
    const auto offset = cursor - display_base;
    if (offset % 0x28U + (de ? 4U : 5U) > 0x28U || offset / 0x28U + 8U > 200U)
        return std::nullopt;
    const auto packed = memory.read_linear_range(0x1e9da, 4);
    const auto lower = memory.read_linear_range(0x1fede, 16), upper = memory.read_linear_range(0x1feee, 16);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!packed || !lower || !upper || !font || !bg || !fg) return std::nullopt;
    std::string glyphs;
    bool alternate = false, ended = false;
    for (auto byte : *packed) {
        for (auto nibble : {unsigned(byte >> 4U), unsigned(byte & 15U)}) {
            if (!nibble) { ended = true; break; }
            if (nibble == 1) { alternate = !alternate; continue; }
            const auto code = (alternate ? *upper : *lower)[nibble];
            if (code < 0x20 || code > 0x7e) return std::nullopt;
            glyphs.push_back(code == 0x20 ? ' ' : static_cast<char>(code - (glyphs.empty() ? 0x20 : 0)));
        }
        if (ended) break;
    }
    if (!ended || glyphs != (fr ? "Terre" : de ? "Erde" : "Earth")) return std::nullopt;
    // The packed-name service stops at the zero nibble without drawing a
    // trailing space. The caller resumes at $20b18.
    NativeRuntimeEffectBatch batch{identity, true, {}};
    for (std::size_t x = 0; x < glyphs.size(); ++x)
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto at = cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(at, 1)) return std::nullopt;
                const auto bits = (*font)[(static_cast<unsigned char>(glyphs[x]) - 0x20U) * 8U + y];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, at}, W::byte,
                    NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>(pixel)});
            }
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, W::longword,
        NativeRuntimeByteOrder::big_endian, cursor + static_cast<std::uint32_t>(glyphs.size())});
    if (!memory.apply(batch).accepted) return std::nullopt;
    return DeuterosShuttlePlanetTextEon{0x20b18, 0, en ? 0x799daU : fr ? 0x15958U : 0x181d8U,
        en ? "deuteros.amiga.shuttle-view.earth" : fr ? "deuteros.amiga.title.earth-french" : "deuteros.amiga.title.earth",
        4, cursor, static_cast<std::uint32_t>(glyphs.size())};
}
} // namespace eon
