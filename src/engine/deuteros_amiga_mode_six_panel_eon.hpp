#pragma once

#include "engine/deuteros_amiga_mode_six_numeric_eon.hpp"
#include "engine/deuteros_amiga_bay_selection_eon.hpp"

namespace eon {

struct DeuterosAmigaModeSixPanelEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, installed_map = 0;
    // Source identities for presentation localization. Each is a text table index.
    std::array<std::uint16_t, 4> bay_labels{};
    bool german = false, shuttle_viewport = false;
};

// $31cbc draws into the 56-byte-stride work area, then $2d53c copies
// 28 bytes per row to the display. Admit only planet type zero with
// the second generated team in the first bay and the other bays empty.
[[nodiscard]] inline DeuterosAmigaModeSixPanelEon
advance_deuteros_amiga_mode_six_paused_panel(const DeuterosAmigaModeSixNumericEon& numeric,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const DeuterosAmigaBaySelectionEon* selected = nullptr) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaModeSixPanelEon out;
    const bool german = read(memory, 0x1c5da, 2) == 0x0d22;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!numeric.accepted || !numeric.eon_rendered || numeric.original_execution_observed
        || numeric.stop_before_address != 0x31b74 || !numeric.generation || numeric.generation != graphics.generation
        || !numeric.selection_sequence || !numeric.host_event_count || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || (graphics.display_base < 0x2bec0U && graphics.display_base + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x19d28, 4) != 0x19e04
        || read(memory, 0x19e06, 1) != 0 || read(memory, 0x19e08, 1) != 0
        || read(memory, 0x19d2c, 4) != 0x19e0a || read(memory, 0x19d30, 4) != 0
        || (selected ? (!selected->accepted || selected->generation != numeric.generation
                || selected->team != 2 || selected->slot < 1 || selected->slot > 4
                || read(memory, 0x19dc6, 2) != 2 || read(memory, 0x19e0a, 2) != 0)
            : (read(memory, 0x19e0a, 2) != 2 || read(memory, 0x19dc6, 2) != 0))
        || read(memory, 0x19e0c, 2) != 0
        || read(memory, 0x19e0e, 2) != 0 || read(memory, 0x19e10, 2) != 0
        || read(memory, 0x197ca, 2) != 0x4103
        || (!german && read(memory, 0x1c5da, 2) != 0x0c33) || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x3187c, 4) != 0x21692
        || read(memory, 0x31874, 1) != 0 || read(memory, 0x3186c, 2) != 0
        || read(memory, 0x1c33a, 1) != 1
        || !matches(memory, 0x318e2, 0x50, "101051df49bfceb079b9e2b83a76dd9c6a4023f3208c58fecf04cc7f165d363e")
        || !matches(memory, 0x319d6, 0x12, "05974cbea6f8f3c03ce7781d9d5dc407942b4f1e929e3480928b4a254b9b6081")
        || !matches(memory, 0x31cbc, 0x10c, "24cc32def21733768f401fab91484cff455cd92c13ef941463716371bcd1b86b")
        || !matches(memory, 0x31bea, 0xd0, "ba9697a3971b3429a8844a08fe9e881c17571ede85810b823c874504407cc361")
        || !matches(memory, 0x2d3de, 0x1c, "cdf08c10fdb52fe64f7b6774bf52b89931a010c21e9168cbb2b6d6f87cce19fc")
        || !matches(memory, 0x2db40, 0x94, "208349f04610d1369e812d16bddffeac88b21c286cb6e33b942d43c20da02f17")
        || !matches(memory, 0x2d53c, 0x40, "40f801db808d4d6bfcc33780bc221b08ef4bbfdc1af94db022b8d39f70de9f65")
        || !matches(memory, 0x2d6a0, 12, "42dd38a3c88ec3d6b6f3b598af0c7d644cc7e86938b8f694c9b769b9e7c25fe0")
        || !matches(memory, 0x2dbe0, 4, "08efea1c0957a5a1fe019e6edb21fdc9fbe5de2213487eab7a05e06eca1c9784")
        || !matches(memory, 0x4167c, 14, "cb1c9e34b575fdcdaec251eac02034defff3f11313f0f8c1e72d451ccfe82088")
        || (!matches(memory, 0x4161a, 14, "9ba5ee2f6f8eba5af921eb4c33dec3592be975a70cde01e5056cf7b0b471caef")
            && !matches(memory, 0x4161a, 14, "f36bcbb8aa69f0b69aa08a6ce5a8c68fab3037fd963acc7aa970195ed43ecaad"))
        || !matches(memory, german ? 0x1cffa : 0x1cf20, german ? 16 : 13, german
            ? "93f10d7f3d6b7c6191b2c8fcc76217b31d6ba73351e664525d387bf196b555ed"
            : "fcf149cd749f99fb570280c3ec02ff7d3f5005dd5708df5b6070007f3884d606")
        || !matches(memory, german ? 0x1d00b : 0x1cf2d, german ? 13 : 17, german
            ? "7c67a4b862a9f30ca5de861c66b5be3e101aca14732d4bd82f0b158006c9ef65"
            : "cfd0cd81328d9b9b023000b8d6b732a0a2f0dbdab50227d2d71d0649faf5670c")
        || !matches(memory, 0x40ccc, 7, "6083842237a80f78b09e0f744d96585c671fd4fd6d0aff2273309090e1bb86f8")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1fefe, 0x9a, "00d149842c13178b7c868e15a8d4b74309b0b18e20ab5e7c4f3bea05381a6c52")
        || !matches(memory, 0x24082, 0x54, "e6de3e1b1edb93211c54e08719c5417bbad51bf60c28535d82073b3777d66a41")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
        || read(memory, 0x40b6c, 2) != 0x166)
        return fail("Mode-6 paused panel lacks its owned planet, team or source");
    const auto base = deuteros_amiga_mode_six_decode(memory, 0x75582, 6303,
        "0e996dcf5a3f8f2aa3e1de00b51eb9f832d7fa8c9995f2ae4bd66d4bc339e071", 56, 116);
    const auto tile = deuteros_amiga_mode_six_decode(memory, 0x7445a, 31,
        "1fc920bf9a6832020bd091c7b227f0b158ee73dbe99f772fa2552b09f81d3bc0", 16, 4);
    const auto masks = memory.read_linear_range(0x1f8ec, 0x80), font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto lower = memory.read_linear_range(0x1fede, 16), upper = memory.read_linear_range(0x1feee, 16);
    const auto packed = memory.read_linear_range(0x40ccc, 7), color = memory.read_linear_range(0x2dbe0, 4);
    const auto productivity = read(memory, 0x197cc, 1);
    if (!base || !tile || !masks || !font || !lower || !upper || !packed || !color
        || !productivity || *productivity > 200
        || to_hex(sha256(*base)) != "5dee5dd082503fc99d5705c18b5db9e8358fdcd6a2a410724cd458828d49f814"
        || to_hex(sha256(*tile)) != "c1b7c97722198ea4ec46dd1211c35c6600a11484911774c3e77aef82ee8854f8")
        return fail("Mode-6 paused panel graphics are unowned");
    std::array<std::uint8_t, 4U * 6720U> pixels{};
    const auto put = [&](const std::vector<std::uint8_t>& image, unsigned width, unsigned height, unsigned y) {
        const auto row = ((width + 3U) / 4U) * 2U;
        for (unsigned p = 0; p < 4; ++p) for (unsigned r = 0; r < height; ++r)
            for (unsigned x = 0; x < row; ++x)
                pixels[p * 6720U + (y + r) * 56U + x] = image[(p * height + r) * row + x];
    };
    put(*base, 56, 116, 0);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 8; y < 120; ++y)
        for (unsigned x = 0; x < 8; ++x) pixels[p * 6720U + y * 56U + x] = (*color)[p];
    for (const unsigned y : {32U, 60U, 88U, 116U}) put(*tile, 16, 4, y);
    const auto draw = [&](unsigned x, unsigned y, std::span<const std::uint8_t> glyphs, unsigned fg, unsigned bg) {
        if (x + glyphs.size() > 56 || y + 8U > 120 || fg > 15 || bg > 15) return false;
        for (unsigned col = 0; col < glyphs.size(); ++col) {
            if (glyphs[col] < 32 || glyphs[col] > 126) return false;
            for (unsigned r = 0; r < 8; ++r) for (unsigned p = 0; p < 4; ++p) {
                const auto bits = (*font)[(glyphs[col] - 32U) * 8U + r];
                pixels[p * 6720U + (y + r) * 56U + x + col] =
                    ((*masks)[bg * 8U + p * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*masks)[fg * 8U + p * 2U + 1U] & bits);
            }
        }
        return true;
    };
    const auto artisan = memory.read_linear_range(german ? 0x1cffe : 0x1cf24, german ? 12 : 8);
    const auto vacant = memory.read_linear_range(german ? 0x1d00f : 0x1cf31, 8);
    constexpr std::array<std::uint8_t, 3> spaces{' ', ' ', ' '};
    if (!artisan || !vacant) return fail("Mode-6 bay text is unowned");
    std::array<std::uint8_t, 16> name{};
    unsigned size = 0; bool alternate = false, terminated = false;
    for (const auto byte : *packed) {
        for (const auto nibble : {unsigned(byte >> 4U), unsigned(byte & 15U)}) {
            if (!nibble) { terminated = true; break; }
            if (nibble == 1) { alternate = !alternate; continue; }
            const auto glyph = (alternate ? *upper : *lower)[nibble] - (size ? 0 : 32);
            if (glyph < 32 || glyph > 126 || size >= name.size()) return fail("Mode-6 team name differs");
            name[size++] = static_cast<std::uint8_t>(glyph);
        }
        if (terminated) break;
    }
    if (!terminated || size != 8) return fail("Mode-6 team name is outside its admitted size");
    std::array<std::uint8_t, 5> digits{' ', ' ', ' ', ' ', '0'};
    auto value = *productivity;
    for (unsigned i = 5; i > 0; --i) {
        digits[i - 1U] = static_cast<std::uint8_t>('0' + value % 10U);
        value /= 10U; if (!value) break;
    }
    if (!selected && (!draw(0, 8, *artisan, 15, 8) || !draw(0, 16, {name.data(), size}, 15, 8)
        || !draw(0, 24, digits, 15, 8) || !draw(5, 24, spaces, 15, 8)))
        return fail("Mode-6 occupied bay text exceeds its work area");
    constexpr std::array<std::uint8_t, 8> blank{' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    for (const unsigned row : {2U, 8U, 14U, 20U}) {
        if (row == 2 && !selected) continue;
        if (!draw(0, (row + 2U) * 4U, *vacant, 0, 3) || !draw(0, row * 4U, blank, 0, 3)
            || !draw(0, (row + 4U) * 4U, blank, 0, 3))
            return fail("Mode-6 vacant bay text exceeds its work area");
    }
    NativeRuntimeEffectBatch effects{"deuteros-mode-six-paused-panel-" + std::to_string(numeric.generation)
        + "-" + std::to_string(numeric.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, v});
    };
    // Publish only bytes written by the original work-area operations.
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < 120; ++y) {
        const unsigned width = y < 116 ? 28 : 8;
        for (unsigned x = 0; x < width; ++x) {
            const auto i = p * 6720U + y * 56U + x;
            add(0x256c0U + i, W::byte, pixels[i]);
            if (y < 116)
                add(graphics.display_base + p * 0x1f40U + (52U + y) * 40U + 10U + x, W::byte, pixels[i]);
        }
    }
    add(0x1f994, W::longword, 56); add(0x1f998, W::longword, 6720);
    add(0x410c8, W::word, 16); add(0x410ca, W::word, 0x8004);
    add(0x410cc, W::word, 4); add(0x410ce, W::word, 4); add(0x4161e, W::word, 116);
    add(0x1faec, W::word, 27); add(0x1f98c, W::byte, 0); add(0x1f98e, W::byte, 0);
    add(0x1f96c, W::longword, 0x1f8ec); add(0x1f970, W::longword, 0x1f8ec + 3U * 8U);
    add(0x1f974, W::longword, 0x256c0 + 96U * 56U + 8U);
    add(0x3186e, W::byte, 0); add(0x3186f, W::byte, 0);
    add(0x222b2, W::longword, 0x21692); add(0x22d34, W::word, 6);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = numeric.generation; out.selection_sequence = numeric.selection_sequence;
    out.host_event_count = numeric.host_event_count; out.stop_before_address = 0x326c6;
    out.installed_map = 0x21692; out.bay_labels = selected ? std::array<std::uint16_t, 4>{0x93, 0x93, 0x93, 0x93}
        : std::array<std::uint16_t, 4>{0x92, 0x93, 0x93, 0x93}; out.german = german;
    out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
