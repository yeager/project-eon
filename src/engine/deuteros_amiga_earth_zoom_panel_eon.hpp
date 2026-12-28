#pragma once

#include "deuteros_amiga_earth_zoom_text_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthZoomPanelEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, installed_map = 0, installed_callback = 0;
    std::array<std::uint16_t, 4> bay_labels{};
};

// $31b74 falls through $318e2
// and $319d6 to $31cbc, then $2d53c and $326be. $32460 jumps to
// $20cee; stop before its actual indirect callback at $20d62.
[[nodiscard]] inline DeuterosAmigaEarthZoomPanelEon
project_deuteros_amiga_earth_zoom_panel(const DeuterosAmigaEarthZoomTextEon& text,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaEarthZoomPanelEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    // The title loader replaces the $1c482 workspace for French and German.
    // Each $93 entry points into that selected workspace.
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0x0c33, fr = language == 0x0d0c, de = language == 0x0d22;
    const std::uint32_t stream = en ? 0x1cf2dU : fr ? 0x1cff7U : 0x1d00bU;
    const std::uint32_t control = en ? 0x1d002U : fr ? 0x1d0d7U : 0x1d0fdU;
    const auto stream_hash = en ? "cfd0cd81328d9b9b023000b8d6b732a0a2f0dbdab50227d2d71d0649faf5670c"
        : fr ? "7f39c176419051586a4923b130d78c45f0542cd02d9a11263663995587e9c458"
             : "7ed04225b5eeb0ccf1c68717fa893b1cfd641fe5087a1f7a92f52c88e757c10c";
    if (!text.accepted || !text.eon_rendered || text.original_execution_observed
        || text.stop_before_address != 0x31b6c || !text.generation || !text.host_event_count
        || text.generation != graphics.generation || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - 0x7d00U
        || (graphics.display_base < 0x2ccc0U && graphics.display_base + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !(en || fr || de) || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c482U + 0x93U * 2U, 2) != stream - 0x1c482U
        || read(memory, 0x1c482U + 0x9fU * 2U, 2) != control - 0x1c482U
        || read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e04, 2) != 1
        || read(memory, 0x19e06, 1) != 1 || read(memory, 0x19e08, 1) != 0
        || read(memory, 0x19d2c, 4) != 0x19e0a || read(memory, 0x19d30, 4) != 0x1a376
        || read(memory, 0x1a376, 2) != 0 || read(memory, 0x1a0ae, 1) >= 100
        || read(memory, 0x31870, 1) != 0 || read(memory, 0x31874, 1) != 0
        || read(memory, 0x3186c, 2) != 0x83 || read(memory, 0x1c33a, 1) != 1
        || read(memory, 0x365d0, 1) != 0 || read(memory, 0x22d34, 2) != 6
        || read(memory, 0x222aa, 4) != 0x20d62
        || read(memory, 0x1f98c, 2) != 0 || read(memory, 0x1f994, 4) != 40
        || read(memory, 0x1f998, 4) != 0x1f40
        || !matches(memory, 0x31b74, 0x3e, "fb4f43e600cb08aedc336a0fa6ad7e4a4a5660ff3ea452233fa0b9181b9238af")
        || !matches(memory, 0x318e2, 0x50, "101051df49bfceb079b9e2b83a76dd9c6a4023f3208c58fecf04cc7f165d363e")
        || !matches(memory, 0x319d6, 0x12, "05974cbea6f8f3c03ce7781d9d5dc407942b4f1e929e3480928b4a254b9b6081")
        || !matches(memory, 0x31cbc, 0x10c, "24cc32def21733768f401fab91484cff455cd92c13ef941463716371bcd1b86b")
        || !matches(memory, 0x31bea, 0xd0, "ba9697a3971b3429a8844a08fe9e881c17571ede85810b823c874504407cc361")
        || !matches(memory, 0x2d3de, 0x1c, "cdf08c10fdb52fe64f7b6774bf52b89931a010c21e9168cbb2b6d6f87cce19fc")
        || !matches(memory, 0x2db40, 0x94, "208349f04610d1369e812d16bddffeac88b21c286cb6e33b942d43c20da02f17")
        || !matches(memory, 0x2d53c, 0x40, "40f801db808d4d6bfcc33780bc221b08ef4bbfdc1af94db022b8d39f70de9f65")
        || !matches(memory, 0x2dbe0, 4, "08efea1c0957a5a1fe019e6edb21fdc9fbe5de2213487eab7a05e06eca1c9784")
        || !matches(memory, 0x41334, 14, "723e084b9a9e7b73471c6cc7d5d069b4d0f8383f909d8dc9da8e044d95316c9b")
        || !matches(memory, 0x41342, 14, "20a93ff12e6be89b1b10a7fc65df120784cd250994beb6a4c22d645fd75ee1a7")
        || !matches(memory, 0x4128e, 14, "41ce1f1460bc0a17fef8abc87ac49f6b18dbd8fb17391b5649b9dfe5f68b5099")
        || !matches(memory, stream, 17, stream_hash)
        || !matches(memory, control, 8, "201ecebb949fabcbc7638968f1c17784f4cb63fbb8242e420407d19e03ef4db8")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
        || !matches(memory, 0x20cee, 0x12, "e391a7bb0784177e16b399db3e63198a9ab4ca56a7a00b6521da52d14ae02478")
        || !matches(memory, 0x326be, 10, "72f5336071106f74aaf2ce091de3bd89af7da59ad4a1c5d9bcf1159fdf648339"))
        return fail("Earth zoom panel lacks its owned source or state");
    const auto base = deuteros_amiga_mode_six_decode(memory, 0x75582, 6303,
        "0e996dcf5a3f8f2aa3e1de00b51eb9f832d7fa8c9995f2ae4bd66d4bc339e071", 56, 116);
    const auto tile = deuteros_amiga_mode_six_decode(memory, 0x7445a, 31,
        "1fc920bf9a6832020bd091c7b227f0b158ee73dbe99f772fa2552b09f81d3bc0", 16, 4);
    const auto b = deuteros_amiga_mode_six_decode(memory, 0x44f10, 2272,
        "5f6b3702ac56c7992142db83dec8366aacaa704c615b7e254af843f9e94dfc50", 32, 54);
    const auto c = deuteros_amiga_mode_six_decode(memory, 0x43940, 1152,
        "4dddf0c6780f091edd65387aa3818ac8c5ccc54a537124d0c65d68198f450ff1", 24, 40);
    const auto colors = memory.read_linear_range(0x1f8ec, 0x80);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto vacant = memory.read_linear_range(stream + 4U, 8);
    const auto fill = memory.read_linear_range(0x2dbe0, 4);
    const auto display = memory.read_linear_range(graphics.display_base, 0x7d00);
    if (!base) return fail("Earth zoom base is unowned");
    if (!tile) return fail("Earth zoom tile is unowned");
    if (!b) return fail("Earth zoom sprite B is unowned");
    if (!c) return fail("Earth zoom sprite C is unowned");
    if (!colors || !font || !vacant || !fill || !display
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
        const auto team = read(memory, 0x19e0aU + slot * 2U, 2);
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
        if (!matches(memory, 0x24082, 0x54,
                "e6de3e1b1edb93211c54e08719c5417bbad51bf60c28535d82073b3777d66a41"))
            return fail("Earth zoom occupied name service differs");
        if (!matches(memory, 0x240ce, 14, "dc95b1e696ac8eeeede405afafd66bf19f6546464e5a466ce98b0a512197b0f1"))
            return fail("Earth zoom occupied name return differs");
        if (read(memory, 0x1c482U + 0x92U * 2U, 2) != artisan_stream - 0x1c482U)
            return fail("Earth zoom occupied label index differs");
        if (!matches(memory, artisan_stream, de ? 16 : 13, de
                ? "93f10d7f3d6b7c6191b2c8fcc76217b31d6ba73351e664525d387bf196b555ed"
                : "fcf149cd749f99fb570280c3ec02ff7d3f5005dd5708df5b6070007f3884d606"))
            return fail("Earth zoom occupied label differs");
        const auto record = 0x197c2U + (*team - 1U) * 8U;
        const auto flags = read(memory, record, 1), name_index = read(memory, record + 1U, 1);
        const auto value = read(memory, record + 2U, 1);
        if (!flags || (*flags & 0xc0U) != 0x40U || !name_index || (*name_index != 2 && *name_index != 3)
            || !value || *value > 200U) return fail("Earth zoom occupied bay record differs");
        const bool second = *name_index == 3;
        const auto name_address = second ? 0x40cccU : 0x40cc5U;
        if (read(memory, 0x40b66U + *name_index * 2U, 2) != name_address - 0x40b66U
            || !matches(memory, name_address, 7, second
                ? "6083842237a80f78b09e0f744d96585c671fd4fd6d0aff2273309090e1bb86f8"
                : "ea18dc118bf0a337edf7875eacb0b132366adade87c2daea245d5234698e997e")
            || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
            || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82"))
            return fail("Earth zoom occupied bay name differs");
        const auto packed = memory.read_linear_range(name_address, 7);
        const auto lower = memory.read_linear_range(0x1fede, 16), upper = memory.read_linear_range(0x1feee, 16);
        const auto artisan = memory.read_linear_range(artisan_stream + 4U, de ? 12 : 8);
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
    const auto composite = [&](const std::vector<std::uint8_t>& image, unsigned width, unsigned height, unsigned y0) {
        const unsigned row = ((width + 3U) / 4U) * 2U;
        put(image, width, height, 28, 0);
        for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < row; ++x) {
            std::uint8_t mask = 0;
            for (unsigned p = 0; p < 4; ++p) mask |= image[(p * height + y) * row + x];
            for (unsigned p = 0; p < 4; ++p) {
                auto& dst = work[p * 6720U + (y0 + y) * 56U + 12U + x];
                const auto src = image[(p * height + y) * row + x];
                dst = static_cast<std::uint8_t>((dst | mask) & (src | static_cast<std::uint8_t>(~mask)));
            }
        }
    };
    composite(*b, 32, 54, 22); composite(*c, 24, 40, 76);
    NativeRuntimeEffectBatch effects{"deuteros-earth-zoom-panel-" + std::to_string(text.generation)
        + "-" + std::to_string(text.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, v});
    };
    for (std::size_t i = 0; i < work.size(); ++i)
        if (written[i]) add(0x256c0U + static_cast<std::uint32_t>(i), W::byte, work[i]);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < 116; ++y)
        for (unsigned x = 0; x < 28; ++x) {
            const auto v = work[p * 6720U + y * 56U + x];
            const auto offset = p * 0x1f40U + (52U + y) * 40U + 10U + x;
            if (v != (*display)[offset]) add(graphics.display_base + offset, W::byte, v);
        }
    add(0x1f98e, W::byte, 0); add(0x1f994, W::longword, 56); add(0x1f998, W::longword, 6720);
    add(0x3186e, W::byte, 0); add(0x3186f, W::byte, 0);
    add(0x410c8, W::word, 24); add(0x410ca, W::word, 0x8028);
    add(0x410cc, W::word, 6); add(0x410ce, W::word, 40); add(0x4161e, W::word, 116);
    add(0x1faec, W::word, 27); add(0x1f96c, W::longword, 0x1f964);
    add(0x1f970, W::longword, 0x1f904); add(0x1f974, W::longword, 0x26cac);
    // $325d0 installs the secondary Earth City hit table used by $2263a.
    add(0x222b6, W::longword, 0x21850);
    add(0x222b2, W::longword, 0x216ec); add(0x22d34, W::word, 6);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = text.generation; out.host_event_count = text.host_event_count;
    out.stop_before_address = 0x20d62; out.installed_map = 0x216ec; out.installed_callback = 0x20d62;
    out.bay_labels = bay_labels; out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
