#pragma once

#include "deuteros_amiga_earth_zoom_return_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthZoomTextEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::string_view text_key;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, label_cursor = 0;
};

// $31b46 prints the source-selected resource label, then $365e2 prints
// the planet's word and the shuttle's byte. $36670 switches to the
// work bitmap for the small gauge and final three digits.
[[nodiscard]] inline DeuterosAmigaEarthZoomTextEon
project_deuteros_amiga_earth_zoom_text(const DeuterosAmigaEarthZoomReturnEon& prefix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaEarthZoomTextEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0x0c33, fr = language == 0x0d0c, de = language == 0x0d22;
    const std::uint32_t label = en ? 0x1da32U : fr ? 0x1db68U : 0x1dbbfU;
    if (!prefix.accepted || !prefix.eon_rendered || prefix.original_execution_observed
        || prefix.stop_before_address != 0x31b46 || !prefix.generation || !prefix.host_event_count
        || prefix.generation != graphics.generation || !(en || fr || de)
        || graphics.display_byte_count != 0x7d00 || graphics.display_base > 0x1000000U - 0x7d00U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f994, 4) != 40 || read(memory, 0x1f998, 4) != 0x1f40
        || read(memory, 0x19d16, 4) != 0x19d84 || read(memory, 0x19d30, 4) != 0x1a376
        || read(memory, 0x365d0, 1) != 0 || read(memory, 0x1fe54, 1) != 0
        || read(memory, 0x1c482U + 0x132U * 2U, 2) != label - 0x1c482U
        || !matches(memory, label, 11, "12f70d6ba5e74be961ad07b84c89a192f3e55b47a89c18ab62f0edf8b1feb81b")
        || !matches(memory, 0x31b46, 0x2e, "98ced30093042ffdf0e596507511bdef3ab4c526f8f7be37d71b35b34668823e")
        || !matches(memory, 0x365e2, 0x8c, "eb957b49935385263372e9ce7b85f1dec2d02e402bca0d61fd82b0b26cba3c2c")
        || !matches(memory, 0x36670, 0x78, "53d68c8b425b158a8206ee94b5e5a7c2b2f952acdcef36a724ef57de08162b5a")
        || !matches(memory, 0x365d3, 0xf, "c47134c1876acd960e7d7d0b6525284009a0c30ceb048f8ff911e264503d518f")
        || !matches(memory, 0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fbe6, 0x3c, "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1f78e, 0xc8, "67995b760e6322f842a4aad78bd3be3bbd421e5f5450934666c8149dd731f7fb")
        || !matches(memory, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee"))
        return fail("Earth zoom text lacks its owned source or state");
    const auto word = read(memory, 0x19d84U + 0x1eU, 2);
    const auto gauge = read(memory, 0x1a376U + 6U, 1);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto small = memory.read_linear_range(0x1f78e, 0xc8);
    const auto colors = memory.read_linear_range(0x1f8ec, 0x80);
    const auto glyphs = memory.read_linear_range(label + 7U, 3);
    const auto before = memory.read_linear_range(graphics.display_base, 0x7d00);
    if (!word || !gauge || !font || !small || !colors || !glyphs || !before)
        return fail("Earth zoom text data is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-earth-zoom-text-" + std::to_string(prefix.generation)
        + "-" + std::to_string(prefix.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    auto display = *before;
    const auto draw = [&](unsigned x, unsigned color, std::span<const std::uint8_t> chars, bool tiny) {
        const auto& f = tiny ? *small : *font;
        if (x + chars.size() > 40 || color > 15) return false;
        for (unsigned col = 0; col < chars.size(); ++col) {
            if (chars[col] < 32 || (chars[col] - 32U) * 8U + 8U > f.size()) return false;
            for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
                const auto at = p * 0x1f40U + (43U * 4U + y) * 40U + x + col;
                const auto bits = f[(chars[col] - 32U) * 8U + y];
                // $36670 enables $1f98c for the small gauge. Its glyphs
                // preserve the existing background on clear font bits.
                const auto bg = tiny ? display[at] : (*colors)[p * 2U + 1U];
                display[at] = (bg & static_cast<std::uint8_t>(~bits))
                    | ((*colors)[color * 8U + p * 2U + 1U] & bits);
            }
        }
        return true;
    };
    const auto decimal = [](std::uint32_t n, unsigned count) {
        std::array<std::uint8_t, 5> digits{' ', ' ', ' ', ' ', ' '};
        for (unsigned i = count; i > 0; --i) {
            digits[i - 1U] = static_cast<std::uint8_t>('0' + n % 10U);
            n /= 10U; if (!n) break;
        }
        return digits;
    };
    const auto number = decimal(*word, 5), last = decimal(*gauge, 3);
    std::array<std::uint8_t, 8> fill{}, bar{};
    fill.fill('8');
    const unsigned full = *gauge >> 5U, part = (*gauge & 31U) >> 2U;
    bar.fill('7');
    if (part) bar[full] = static_cast<std::uint8_t>(0x2fU + part);
    if (!draw(11, 15, *glyphs, false)
        || !draw(15, 15, {number.data(), 5}, false)
        || !draw(22, 12, fill, true)
        || !draw(22, 14, {bar.data(), full + (part ? 1U : 0U)}, true)
        || !draw(32, 13, {last.data(), 3}, false))
        return fail("Earth zoom text exceeds its owned bitmap");
    for (std::size_t i = 0; i < display.size(); ++i)
        if (display[i] != (*before)[i]) add(graphics.display_base + static_cast<std::uint32_t>(i), W::byte, display[i]);
    const auto cursor = graphics.display_base + 43U * 160U;
    add(0x1faec, W::word, 0x202b); add(0x365d4, W::word, 0x162b);
    add(0x1f98c, W::byte, 0); add(0x1fe54, W::byte, 0);
    add(0x1f99c, W::longword, 0x1f46e); add(0x1f96c, W::longword, 0x1f8ecU + 13U * 8U);
    add(0x1f970, W::longword, 0x1f8ec); add(0x1f978, W::longword, cursor + 22U);
    add(0x1f974, W::longword, cursor + 35U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = prefix.generation; out.host_event_count = prefix.host_event_count;
    out.label_cursor = graphics.display_base + 43U * 160U + 11U;
    out.text_key = en ? "deuteros.amiga.earth-shuttle.resource-label"
        : fr ? "deuteros.amiga.earth-shuttle.resource-label-french"
             : "deuteros.amiga.earth-shuttle.resource-label-german";
    out.stop_before_address = 0x31b6c; out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
