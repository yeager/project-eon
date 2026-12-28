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

// The Earth branch has four empty bays. $31b74 falls through $318e2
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
        || read(memory, 0x19d2c, 4) != 0x19e0a || read(memory, 0x19e0a, 4) != 0
        || read(memory, 0x19e0e, 4) != 0 || read(memory, 0x19d30, 4) != 0x1a376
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
    const auto draw = [&](unsigned y0, std::span<const std::uint8_t> chars) {
        for (unsigned col = 0; col < chars.size(); ++col) {
            if (chars[col] < 32 || chars[col] > 126) return false;
            for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
                const auto bits = (*font)[(chars[col] - 32U) * 8U + y];
                const auto i = p * 6720U + (y0 + y) * 56U + col;
                work[i] =
                    ((*colors)[3U * 8U + p * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*colors)[p * 2U + 1U] & bits);
                written[i] = true;
            }
        }
        return true;
    };
    constexpr std::array<std::uint8_t, 8> blank{' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    for (const unsigned row : {2U, 9U, 16U, 23U})
        if (!draw((row + 2U) * 4U, *vacant) || !draw(row * 4U, blank) || !draw((row + 4U) * 4U, blank))
            return fail("Earth zoom bay text exceeds its admitted geometry");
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
    add(0x222b2, W::longword, 0x216ec); add(0x22d34, W::word, 6);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = text.generation; out.host_event_count = text.host_event_count;
    out.stop_before_address = 0x20d62; out.installed_map = 0x216ec; out.installed_callback = 0x20d62;
    out.bay_labels = {0x93, 0x93, 0x93, 0x93}; out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
