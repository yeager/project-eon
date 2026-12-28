#pragma once

#include "engine/deuteros_amiga_mode_six_panel_eon.hpp"

namespace eon {

// $324f6 redraws the Earth panel after the shuttle callback returns.
// Restore the saved cursor rectangle, draw the heading and numeric fields,
// then project the $31cbc work bitmap and $2d53c viewport transfer.
[[nodiscard]] inline DeuterosAmigaModeSixPanelEon
advance_deuteros_amiga_earth_shuttle_viewport(std::uint64_t generation, std::uint64_t sequence,
    std::uint64_t event, std::uint32_t boundary, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaModeSixPanelEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0x0c33, fr = language == 0x0d0c, de = language == 0x0d22;
    const std::uint32_t stream = en ? 0x1cf2dU : fr ? 0x1cff7U : 0x1d00bU;
    const std::uint32_t control = en ? 0x1d002U : fr ? 0x1d0d7U : 0x1d0fdU;
    const auto stream_hash = en ? "cfd0cd81328d9b9b023000b8d6b732a0a2f0dbdab50227d2d71d0649faf5670c"
        : fr ? "7f39c176419051586a4923b130d78c45f0542cd02d9a11263663995587e9c458"
             : "7ed04225b5eeb0ccf1c68717fa893b1cfd641fe5087a1f7a92f52c88e757c10c";
    if (!generation || !sequence || !event || generation != graphics.generation || boundary != 0x324f6
        || !(en || de) || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - 0x7d00U
        || read(memory, 0x1f168, 4) != graphics.display_base)
        return fail("Earth shuttle viewport receipt or display differs");
    if (read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e04, 2) != 0
        || read(memory, 0x19e06, 1) != 0 || read(memory, 0x19e08, 1) != 0
        || read(memory, 0x19d30, 4) != 0x1a376 || read(memory, 0x31870, 1) != 0
        || read(memory, 0x1c33a, 1) != 1 || read(memory, 0x20a12, 1) != 0
        || read(memory, 0x3f752, 1) != 0 || read(memory, 0x22d34, 2) != 6)
        return fail("Earth shuttle viewport mode state differs: context="
            + std::to_string(read(memory, 0x19e04, 4).value_or(0xffffffffU))
            + " map=" + std::to_string(read(memory, 0x19d30, 4).value_or(0xffffffffU))
            + " flag=" + std::to_string(read(memory, 0x31870, 1).value_or(0xffffffffU))
            + " earth=" + std::to_string(read(memory, 0x1c33a, 1).value_or(0xffffffffU))
            + " service=" + std::to_string(read(memory, 0x20a12, 1).value_or(0xffffffffU))
            + " palette=" + std::to_string(read(memory, 0x3f752, 1).value_or(0xffffffffU))
            + " mode=" + std::to_string(read(memory, 0x22d34, 2).value_or(0xffffffffU)));
    if (read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c482U + 0x93U * 2U, 2) != stream - 0x1c482U
        || read(memory, 0x1c482U + 0x9fU * 2U, 2) != control - 0x1c482U
        || !matches(memory, stream, 17, stream_hash)
        || !matches(memory, control, 8, "201ecebb949fabcbc7638968f1c17784f4cb63fbb8242e420407d19e03ef4db8"))
        return fail("Earth shuttle viewport text table differs");
    if (!matches(memory, 0x324f6, 0x1d2, "598d3dd84496ea4c72b2fe81bf88a73c9c36d37612591be90a83c1336be08d9d")
        || !matches(memory, 0x31aec, 0x2dc, "47fd92187aa6c4bcbd27256a03f39904fb770b566bd2c1c0ca82162db8a8d3fc")
        || !matches(memory, 0x319e8, 0x36, "eb678ae4f882f19540eaef1ff902e3c1fc2f4910ee7baa66db03082a6f80223f")
        || !matches(memory, 0x318e2, 0x50, "101051df49bfceb079b9e2b83a76dd9c6a4023f3208c58fecf04cc7f165d363e")
        || !matches(memory, 0x31cbc, 0x10c, "24cc32def21733768f401fab91484cff455cd92c13ef941463716371bcd1b86b")
        || !matches(memory, 0x2d53c, 0x40, "40f801db808d4d6bfcc33780bc221b08ef4bbfdc1af94db022b8d39f70de9f65"))
        return fail("Earth shuttle viewport code differs");
    const auto saved = memory.read_linear_range(0x2ccc0, 0x700);
    const auto heading = deuteros_amiga_mode_six_decode(memory, 0x6f412, 290,
        "944d0f66e57e51025384b8097ffacf9cb29c1118a1011be424ea46e1cf778a96", 24, 12);
    const auto palette = memory.read_linear_range(0x3f808, 14);
    const auto pending = read(memory, 0x3f7be, 2);
    const auto display0 = memory.read_linear_range(graphics.display_base, 0x7d00);
    if (!saved || !heading || !palette || ((*palette)[0] & 0x80U) || !pending || !display0)
        return fail("Earth shuttle viewport buffers are unowned");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-earth-shuttle-viewport-" + std::to_string(generation)
        + "-" + std::to_string(event), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1be86, W::byte, 1); add(0x3f77e, W::word, 3); add(0x3f7be, W::word, *pending | 3U);
    for (unsigned slot : {0U, 1U}) for (unsigned i = 0; i < 14; ++i)
        add(0x3f7c2U + slot * 14U + i, W::byte, (*palette)[i]);
    add(0x31876, W::byte, 0); add(0x31872, W::byte, 0); add(0x365d0, W::byte, 0xff);
    add(0x19e08, W::byte, 0); add(0x19d30, W::longword, 0); add(0x3186c, W::word, 0);
    add(0x3187c, W::longword, 0x21692);
    for (unsigned p = 0; p < 4; ++p) {
        for (unsigned y = 0; y < 16; ++y) for (unsigned x = 0; x < 28; ++x)
            add(graphics.display_base + p * 0x1f40U + (16U + y) * 40U + 12U + x,
                W::byte, (*saved)[(p * 16U + y) * 28U + x]);
        for (unsigned y = 0; y < 12; ++y) for (unsigned x = 0; x < 12; ++x)
            add(graphics.display_base + p * 0x1f40U + (170U + y) * 40U + 20U + x,
                W::byte, (*heading)[(p * 12U + y) * 12U + x]);
    }
    add(0x410c8, W::word, 24); add(0x410ca, W::word, 0x800c);
    add(0x410cc, W::word, 6); add(0x410ce, W::word, 12);
    auto applied = next.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    DeuterosAmigaModeSixViewPrefixEon prefix;
    prefix.accepted = true; prefix.generation = generation; prefix.selection_sequence = sequence;
    prefix.host_event_count = event; prefix.stop_before_address = 0x31b46;
    const auto numeric = advance_deuteros_amiga_mode_six_empty_numeric(prefix, graphics, next);
    if (!numeric.accepted) return fail(numeric.error);
    // $31b74 selects mode zero with $1c33a set. $31cbc draws the panel.
    auto clear = next.apply({"deuteros-earth-shuttle-viewport-mode-" + std::to_string(generation)
        + "-" + std::to_string(event), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3186e}, W::word,
            NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e08}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!clear.accepted) return fail(clear.error);
    const auto display = next.read_linear_range(graphics.display_base, 0x7d00);
    if (!display) return fail("Earth shuttle viewport display is unowned");
    const auto base = deuteros_amiga_mode_six_decode(next, 0x75582, 6303,
        "0e996dcf5a3f8f2aa3e1de00b51eb9f832d7fa8c9995f2ae4bd66d4bc339e071", 56, 116);
    const auto tile = deuteros_amiga_mode_six_decode(next, 0x7445a, 31,
        "1fc920bf9a6832020bd091c7b227f0b158ee73dbe99f772fa2552b09f81d3bc0", 16, 4);
    const auto colors = next.read_linear_range(0x1f8ec, 0x80);
    const auto font = next.read_linear_range(0x1f46e, 0x2f8);
    const auto vacant = next.read_linear_range(stream + 4U, 8);
    const auto fill = next.read_linear_range(0x2dbe0, 4);
    if (!base) return fail("Earth zoom base is unowned");
    if (!tile) return fail("Earth zoom tile is unowned");
    if (!colors || !font || !vacant || !fill
        || !matches(next, 0x31bea, 0xd0, "ba9697a3971b3429a8844a08fe9e881c17571ede85810b823c874504407cc361")
        || !matches(next, 0x2db40, 0x94, "208349f04610d1369e812d16bddffeac88b21c286cb6e33b942d43c20da02f17")
        || !matches(next, 0x4167c, 14, "cb1c9e34b575fdcdaec251eac02034defff3f11313f0f8c1e72d451ccfe82088")
        || !matches(next, 0x4161a, 14, de
            ? "f36bcbb8aa69f0b69aa08a6ce5a8c68fab3037fd963acc7aa970195ed43ecaad"
            : "9ba5ee2f6f8eba5af921eb4c33dec3592be975a70cde01e5056cf7b0b471caef")
        || !matches(next, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(next, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
        || to_hex(sha256(*base)) != "5dee5dd082503fc99d5705c18b5db9e8358fdcd6a2a410724cd458828d49f814"
        || to_hex(sha256(*tile)) != "c1b7c97722198ea4ec46dd1211c35c6600a11484911774c3e77aef82ee8854f8")
        return fail("Earth zoom panel graphics are unowned");
    std::array<std::uint8_t, 4U * 6720U> work{};
    std::array<bool, 4U * 6720U> written{};
    const auto put = [&work, &written](const std::vector<std::uint8_t>& image, unsigned width,
                              unsigned height, unsigned x0, unsigned y0) {
        const unsigned row = ((width + 3U) / 4U) * 2U;
        for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < row; ++x) {
                const auto i = p * 6720U + (y0 + y) * 56U + x0 + x;
                work[i] = image[(p * height + y) * row + x]; written[i] = true;
            }
    };
    put(*base, 56, 116, 0, 0);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 8; y < 120; ++y)
        for (unsigned x = 0; x < 8; ++x) {
            const auto i = p * 6720U + y * 56U + x;
            work[i] = (*fill)[p]; written[i] = true;
        }
    for (const unsigned y : {32U, 60U, 88U, 116U}) put(*tile, 16, 4, 0, y);
    const auto draw = [&](unsigned y0, std::span<const std::uint8_t> chars, unsigned fg = 0, unsigned bg = 3) {
        for (unsigned col = 0; col < chars.size(); ++col) {
            if (chars[col] < 32 || chars[col] > 126) return false;
            for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
                const auto bits = (*font)[(chars[col] - 32U) * 8U + y];
                const auto i = p * 6720U + (y0 + y) * 56U + col;
                work[i] =
                    ((*colors)[bg * 8U + p * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*colors)[fg * 8U + p * 2U + 1U] & bits);
                written[i] = true;
            }
        }
        return true;
    };
    constexpr std::array<std::uint8_t, 8> blank{' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    std::array<std::uint16_t, 4> bay_labels{};
    for (unsigned slot = 0; slot < 4; ++slot) {
        const unsigned row = 2U + slot * 7U;
        const auto team = read(next, 0x19e0aU + slot * 2U, 2);
        if (!team) return fail("Earth zoom bay is unowned");
        bay_labels[slot] = *team ? 0x92 : 0x93;
        if (!*team) {
            if (!draw((row + 2U) * 4U, *vacant) || !draw(row * 4U, blank) || !draw((row + 4U) * 4U, blank))
                return fail("Earth zoom bay text exceeds its admitted geometry");
            continue;
        }
        // $31bea/$31c36 and $240ce admit the first two Artisan records.
        // Other skill branches and names remain separate boundaries.
        if ((!en && !de) || *team > 2) return fail("Earth zoom occupied bay language or team unsupported");
        const auto artisan_stream = de ? 0x1cffaU : 0x1cf20U;
        if (!matches(next, 0x24082, 0x54,
                "e6de3e1b1edb93211c54e08719c5417bbad51bf60c28535d82073b3777d66a41"))
            return fail("Earth zoom occupied name service differs");
        if (!matches(next, 0x240ce, 14, "dc95b1e696ac8eeeede405afafd66bf19f6546464e5a466ce98b0a512197b0f1"))
            return fail("Earth zoom occupied name return differs");
        if (read(next, 0x1c482U + 0x92U * 2U, 2) != artisan_stream - 0x1c482U)
            return fail("Earth zoom occupied label index differs");
        if (!matches(next, artisan_stream, de ? 16 : 13, de
                ? "93f10d7f3d6b7c6191b2c8fcc76217b31d6ba73351e664525d387bf196b555ed"
                : "fcf149cd749f99fb570280c3ec02ff7d3f5005dd5708df5b6070007f3884d606"))
            return fail("Earth zoom occupied label differs");
        const auto record = 0x197c2U + (*team - 1U) * 8U;
        const auto flags = read(next, record, 1), name_index = read(next, record + 1U, 1);
        const auto value = read(next, record + 2U, 1);
        if (!flags || (*flags & 0xc0U) != 0x40U || !name_index || (*name_index != 2 && *name_index != 3)
            || !value || *value > 200U) return fail("Earth zoom occupied bay record differs");
        const bool second = *name_index == 3;
        const auto name_address = second ? 0x40cccU : 0x40cc5U;
        if (read(next, 0x40b66U + *name_index * 2U, 2) != name_address - 0x40b66U
            || !matches(next, name_address, 7, second
                ? "6083842237a80f78b09e0f744d96585c671fd4fd6d0aff2273309090e1bb86f8"
                : "ea18dc118bf0a337edf7875eacb0b132366adade87c2daea245d5234698e997e")
            || !matches(next, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
            || !matches(next, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82"))
            return fail("Earth zoom occupied bay name differs");
        const auto packed = next.read_linear_range(name_address, 7);
        const auto lower = next.read_linear_range(0x1fede, 16), upper = next.read_linear_range(0x1feee, 16);
        const auto artisan = next.read_linear_range(artisan_stream + 4U, de ? 12 : 8);
        if (!packed || !lower || !upper || !artisan) return fail("Earth zoom occupied bay text is unowned");
        std::array<std::uint8_t, 8> name{};
        unsigned length = 0; bool alternate = false, terminated = false;
        for (const auto byte : *packed) {
            for (const auto nibble : {unsigned(byte >> 4U), unsigned(byte & 15U)}) {
                if (!nibble) { terminated = true; break; }
                if (nibble == 1) { alternate = !alternate; continue; }
                const auto glyph = (alternate ? *upper : *lower)[nibble] - (length ? 0 : 32);
                if (glyph < 32 || glyph > 126 || length >= name.size()) return fail("Earth zoom name exceeds its row");
                name[length++] = static_cast<std::uint8_t>(glyph);
            }
            if (terminated) break;
        }
        std::array<std::uint8_t, 8> digits{' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
        auto n = *value;
        for (unsigned i = 3; i > 0; --i) {
            digits[i - 1U] = static_cast<std::uint8_t>('0' + n % 10U);
            n /= 10U; if (!n) break;
        }
        if (!terminated || length != name.size() || !draw(row * 4U, *artisan, 15, 8)
            || !draw((row + 2U) * 4U, name, 15, 8) || !draw((row + 4U) * 4U, digits, 15, 8))
            return fail("Earth zoom occupied bay text exceeds its row");
    }

    NativeRuntimeEffectBatch panel{"deuteros-earth-shuttle-panel-" + std::to_string(generation)
        + "-" + std::to_string(event), true, {}};
    const auto put_byte = [&panel](std::uint32_t at, std::uint8_t value) {
        panel.effects.push_back({panel.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, W::byte,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto put_value = [&panel](std::uint32_t at, W width, std::uint32_t value) {
        panel.effects.push_back({panel.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::size_t i = 0; i < work.size(); ++i)
        if (written[i]) put_byte(0x256c0U + static_cast<std::uint32_t>(i), work[i]);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < 116; ++y)
        for (unsigned x = 0; x < 28; ++x) {
            const auto v = work[p * 6720U + y * 56U + x];
            const auto offset = p * 0x1f40U + (52U + y) * 40U + 10U + x;
            if (v != (*display)[offset]) put_byte(graphics.display_base + offset, v);
        }
    put_value(0x1f98e, W::byte, 0); put_value(0x1f994, W::longword, 56);
    put_value(0x1f998, W::longword, 6720);
    put_value(0x410c8, W::word, 24); put_value(0x410ca, W::word, 0x8028);
    put_value(0x410cc, W::word, 6); put_value(0x410ce, W::word, 40);
    put_value(0x4161e, W::word, 116); put_value(0x1faec, W::word, 27);
    put_value(0x1f96c, W::longword, 0x1f964); put_value(0x1f970, W::longword, 0x1f904);
    put_value(0x1f974, W::longword, 0x26cac); put_value(0x222b2, W::longword, 0x21692);
    put_value(0x22d34, W::word, 6);
    applied = next.apply(panel);
    if (!applied.accepted) return fail(applied.error);
    out.generation = generation; out.selection_sequence = sequence; out.host_event_count = event;
    out.stop_before_address = 0x326c6; out.installed_map = 0x21692;
    out.bay_labels = bay_labels; out.german = de; out.shuttle_viewport = true;
    out.accepted = out.eon_rendered = true;
    memory = std::move(next);
    return out;
}

} // namespace eon
