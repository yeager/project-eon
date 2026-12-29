#pragma once

#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"

namespace eon {

// $30666 selects the record's planet index for type zero. The packed
// decoder emits glyphs until its zero nibble, with no trailing space.
[[nodiscard]] inline std::optional<DeuterosShuttlePlanetTextEon>
advance_deuteros_shuttle_name_eon(NativeRuntimeMemory& memory, std::uint32_t record,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18 || read(memory, 0x19d30, 4) != record
        || read(memory, record + 2, 2) != 1 || read(memory, record + 0xc, 1) != 0
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 1
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec)
        return std::nullopt;
    const auto display = read(memory, 0x1f168, 4);
    const auto cursor = read(memory, 0x1f974, 4);
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0x0c33, fr = language == 0x0d0c, de = language == 0x0d22;
    if (!(en || fr || de) || !display || *display < 0x70000U
        || *display > 0x1000000U - 0x7d00U || cursor != *display + 0x290U
        || !memory.read_linear_range(*display, 0x7d00)) return std::nullopt;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x3065e, 0x26, "8dc5afce1146de043349f4338109a07f022a0e4d89b6e380f9c42fd8b10ad5c8"},
        {0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022"},
        {0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771"},
        {0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"},
        {0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"}})
        if (!matches(memory, at, size, hash)) return std::nullopt;
    const auto packed = memory.read_linear_range(0x1e9da, 4);
    const auto lower = memory.read_linear_range(0x1fede, 16), upper = memory.read_linear_range(0x1feee, 16);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    if (!packed || !lower || !upper || !font || !fg
        || to_hex(sha256(*packed)) != (en ? "bd4971c53e6d56e2f85e7147bb6d02360c0b018d6862a6e46c2c787ba273c0d5"
            : fr ? "b24bec2147aa0f14b4d0b6f4f10072f5051e84e9425c51f1dc07aed094e79fd0"
            : "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be"))
        return std::nullopt;
    std::string glyphs;
    bool alternate = false, ended = false;
    for (const auto byte : *packed) {
        for (const auto nibble : {unsigned(byte >> 4U), unsigned(byte & 15U)}) {
            if (!nibble) { ended = true; break; }
            if (nibble == 1) { alternate = !alternate; continue; }
            const auto code = (alternate ? *upper : *lower)[nibble];
            if (code < 0x40 || code > 0x7e) return std::nullopt;
            glyphs.push_back(static_cast<char>(code - (glyphs.empty() ? 0x20 : 0)));
        }
        if (ended) break;
    }
    if (!ended || glyphs != (fr ? "Terre" : de ? "Erde" : "Earth")) return std::nullopt;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned x = 0; x < glyphs.size(); ++x)
        for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
            const auto at = *cursor + x + y * 40U + p * 0x1f40U;
            const auto old = read(memory, at, 1);
            if (!old) return std::nullopt;
            const auto bits = (*font)[(static_cast<unsigned char>(glyphs[x]) - 0x20U) * 8U + y];
            add(at, W::byte, (*old & static_cast<std::uint8_t>(~bits))
                | ((*fg)[p * 2U + 1U] & bits));
        }
    add(0x1f974, W::longword, *cursor + static_cast<std::uint32_t>(glyphs.size()));
    if (!memory.apply(batch).accepted) return std::nullopt;
    return DeuterosShuttlePlanetTextEon{0x30694, 0, en ? 0x799daU : fr ? 0x15958U : 0x181d8U,
        en ? "deuteros.amiga.shuttle-view.earth" : fr ? "deuteros.amiga.title.earth-french" : "deuteros.amiga.title.earth",
        4, *cursor, static_cast<std::uint32_t>(glyphs.size())};
}

} // namespace eon
