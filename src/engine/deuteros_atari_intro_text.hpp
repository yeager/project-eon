#pragma once

#include "data/sha256.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace eon {

// Offsets are relative to the admitted state-1 image. The original
// cracktro bytes remain in the borrowed disk. Names in the greeting
// list are left to the original raster.
struct DeuterosAtariIntroTextRange {
    std::string_view key, message, hash;
    std::size_t offset, size;
    unsigned row;
};

inline constexpr std::array deuteros_atari_intro_text_ranges{
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.presenter", "REPLICANTS proudly present",
        "11136f5121753c442fc251d5db8c333dd15fa9ee18c9ed6400c6c7278e77d55f", 0x4800f, 45, 0},
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.cracked", "Cracked by CAMEO",
        "c4c409e2bd07143ca5bf0d5defcd12cc173cfe9f651074cb87aaa81e56246413", 0x48106, 30, 4},
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.thanks", "Thanks to CELTIK for the original",
        "223bd84ceac5236d14179d12e562d1e4ebf3af5b575cba085ce7a7200a648a9a", 0x4813f, 36, 5},
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.special-thanks", "Special thanks to these people",
        "48893c1f84e4b6cc2df434dbbca740b6d2129dd2dd4ae79547f45fe9bf1c642c", 0x48173, 52, 6},
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.greetings", "Greetings to",
        "502021da03e4b1c902d225a2a654d23255af75b7a2b0379ad63c339d35c53957", 0x48229, 26, 9},
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.modem", "If you can sell me a real modem,",
        "eb037f7a4a4b301a650a05f743fceaa79a26c99fdedf4e77d286a3c51f99f38b", 0x483cf, 54, 16},
    DeuterosAtariIntroTextRange{"deuteros.atari.intro.contact", "Contact crazylazycamel.",
        "003adbd38a5f2463a1bb21deaf472527688868186160b1383400f86058b0b5df", 0x4840b, 39, 17}
};

[[nodiscard]] inline bool verify_deuteros_atari_intro_text(std::span<const std::uint8_t> state) {
    if (state.size() != 0x5e400) return false;
    for (const auto& range : deuteros_atari_intro_text_ranges)
        if (to_hex(sha256(state.subspan(range.offset, range.size))) != range.hash) return false;
    return true;
}

[[nodiscard]] inline bool deuteros_atari_intro_text_suppressed(std::size_t offset) {
    for (const auto& range : deuteros_atari_intro_text_ranges)
        if (offset >= range.offset && offset - range.offset < range.size) return true;
    return false;
}

struct DeuterosAtariIntroTextPosition {
    std::uint16_t x = 0, y = 0, width = 0;
};

// Match the original font's variable column advance. The resulting rectangle
// is a layout guide for the host's Unicode renderer, not an original glyph.
[[nodiscard]] inline std::optional<std::array<DeuterosAtariIntroTextPosition, 7>>
deuteros_atari_intro_text_positions(std::span<const std::uint8_t> state) {
    if (!verify_deuteros_atari_intro_text(state)) return std::nullopt;
    const auto word = [&](std::size_t p) {
        return static_cast<unsigned>((state[p] << 8U) | state[p+1]);
    };
    if (to_hex(sha256(state.subspan(0x48550, 96*12))) !=
        "7084697b2b6ade28845b9c5b12415d91f28dae593de73fdf56a0c0a6f9eeef05")
        return std::nullopt;
    std::array<DeuterosAtariIntroTextPosition, 7> result{};
    std::size_t cursor = 0x48006;
    unsigned row = 0;
    while (cursor < 0x48442 && row < 18) {
        const auto y = word(cursor);
        unsigned x = word(cursor+2);
        cursor += 4;
        while (cursor < 0x48442 && state[cursor] >= 0x20) {
            const auto c = state[cursor];
            if (c >= 0x80) return std::nullopt;
            unsigned width = 0;
            for (; width < 6; ++width)
                if (word(0x48550 + (c-0x20)*12 + width*2) == 0xffff) break;
            for (std::size_t i = 0; i < result.size(); ++i) {
                const auto& range = deuteros_atari_intro_text_ranges[i];
                if (cursor >= range.offset && cursor < range.offset + range.size) {
                    if (cursor == range.offset) result[i] = {static_cast<std::uint16_t>(x),
                        static_cast<std::uint16_t>(y), 0};
                    result[i].width = static_cast<std::uint16_t>(result[i].width + width);
                }
            }
            x += width; ++cursor;
        }
        ++cursor; cursor = (cursor+1) & ~std::size_t{1}; ++row;
    }
    if (row != 18) return std::nullopt;
    for (const auto& position : result) if (!position.width || position.x + position.width > 320)
        return std::nullopt;
    return result;
}

} // namespace eon
