#pragma once

#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/sha256.hpp"
#include <array>
#include <string_view>

namespace eon {
struct AtariStartMenuLabel {
    std::string_view key;
    unsigned x, y, width, height;
};
struct AtariStartMenuOverlay {
    std::vector<std::uint8_t> screen;
    std::array<AtariStartMenuLabel, 3> labels;
};

// Project only $27b28's language labels onto a caller-owned source screen.
// The preceding graphical initialization and palette are separate services.
[[nodiscard]] inline std::optional<AtariStartMenuOverlay> project_atari_start_menu_overlay(
    std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> screen,
    bool localized) {
    if (screen.size() != 32000 || disk1.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return std::nullopt;
    const auto first = read_deuteros_atari_physical_raw_range(disk1, 0x55800, 0xb400);
    const auto second = read_deuteros_atari_physical_raw_range(disk1, 0x60c00, 0x12000);
    if (!first || !second) return std::nullopt;
    const auto a = std::span(*first), b = std::span(*second);
    if (to_hex(sha256(a.subspan(0x144cc - 0xb000, 0x33e))) !=
            "95a9b69b9811cf71da04d80c0d87929368906f564f028d3f8787cfeda9ec22f5"
        || to_hex(sha256(b.subspan(0x164e5 - 0x16400, 0x2a))) !=
            "ea42045c0917f99083ccfe79e02a9df47ee605fb7e975ca9431f8d00c9990cd0"
        || to_hex(sha256(b.subspan(0x173d6 - 0x16400, 0x300))) !=
            "97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297"
        || to_hex(sha256(b.subspan(0x17ba0 - 0x16400, 0x90))) !=
            "58ba2666936d78078cd7bb6b3b77f176a9dfca69c1137d4aac8fcc024af1e4c6")
        return std::nullopt;
    const auto text = b.subspan(0xe5, 0x2a);
    if (text[0] != 0x16 || text[3] != 0x10 || text[4] != 15
        || text[5] != 0x11 || text[6] != 0 || text[7] != 7) return std::nullopt;
    constexpr std::array<std::string_view, 3> keys{
        "deuteros.atari.start.language.english", "deuteros.atari.start.language.french",
        "deuteros.atari.start.language.german"};
    AtariStartMenuOverlay result{{screen.begin(), screen.end()}, {}};
    unsigned y = text[2] * 4U, x = text[1] * 8U;
    std::size_t cursor = 8;
    const auto font = b.subspan(0x173d6 - 0x16400, 0x300);
    for (unsigned line = 0; line < 3; ++line, y += 8) {
        const auto start = cursor;
        while (cursor < text.size() && text[cursor] >= 0x20) ++cursor;
        const auto length = cursor - start;
        if (length <= 3 || text[start] != '1' + line || text[start + 1] != ':'
            || text[start + 2] != ' ' || cursor == text.size() || text[cursor] != (line == 2 ? 0 : 8)
            || x + length * 8 > 320 || y + 8 > 200) return std::nullopt;
        // Keep the numeric prefix in the original raster. Only the name
        // receives the catalog translation.
        result.labels[line] = {keys[line], x + 24, y, static_cast<unsigned>((length - 3) * 8), 8};
        for (std::size_t col = 0; col < length; ++col) {
            const auto c = text[start + col];
            if (c >= 0x80) return std::nullopt;
            const auto glyph = (c - 0x20U) * 8U;
            const auto px = x + static_cast<unsigned>(col) * 8U;
            for (unsigned row = 0; row < 8; ++row) {
                const auto offset = (y + row) * 160U + (px / 16U) * 8U + (px % 16U) / 8U;
                const auto ink = localized && col >= 3 ? 0 : font[glyph + row];
                for (unsigned plane = 0; plane < 4; ++plane)
                    result.screen[offset + plane * 2U] = static_cast<std::uint8_t>(ink);
            }
        }
        ++cursor;
    }
    if (cursor != text.size()) return std::nullopt;
    return result;
}

// $1879a returns a translated key only when the IKBD byte changes.
// A release is represented by zero after $1815c; joystick input is excluded.
class AtariStartMenuKeyboard {
public:
    [[nodiscard]] static std::optional<AtariStartMenuKeyboard> begin(
        std::span<const std::uint8_t> disk1) {
        if (disk1.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return std::nullopt;
        const auto code = read_deuteros_atari_physical_raw_range(disk1, 0x60c00, 0x12000);
        if (!code) return std::nullopt;
        const auto bytes = std::span(*code);
        const auto table = bytes.subspan(0x1872a - 0x16400, 0x6c);
        if (to_hex(sha256(table)) != "e86ac39d12b06432c52d4f1094518f3062073f01a0a0225a7e96f5ff7a1ca776"
            || to_hex(sha256(bytes.subspan(0x1879a - 0x16400, 0x78))) !=
                "5340b6f1709302c3c21e85c09b6ea9247c385280ef6d567bce664f97d01d2c93")
            return std::nullopt;
        return AtariStartMenuKeyboard({table[2], table[3], table[4]});
    }
    // Number-row Atari make codes 2..4, or zero when no key is down.
    // Unsupported host keys leave the source state unchanged.
    [[nodiscard]] std::optional<std::uint8_t> poll(unsigned make_code) {
        if (make_code && (make_code < 2 || make_code > 4)) return std::nullopt;
        if (make_code == previous_) return 0;
        previous_ = make_code;
        return make_code ? keys_[make_code - 2] : 0;
    }
private:
    explicit AtariStartMenuKeyboard(std::array<std::uint8_t, 3> keys) : keys_(keys) {}
    std::array<std::uint8_t, 3> keys_;
    unsigned previous_ = 0;
};
} // namespace eon
