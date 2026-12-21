#pragma once

#include "data/sha256.hpp"
#include "game_text_localization.hpp"
#include <algorithm>
#include <array>
#include <optional>
#include <span>

namespace eon {

// $14500 consumes this stream; the initial control bytes set position and
// colours. The glyphs are a separate contiguous range in the loaded payload.
struct DeuterosAtariWaitText {
    std::string id;
    std::string displayed_text;
    unsigned x = 0, y = 0;
    unsigned foreground = 0, background = 0;
};

// Clear only the source glyph cells before the host draws a localized UTF-8
// overlay. Pixels outside the original $14500 write footprint stay intact.
[[nodiscard]] inline bool clear_deuteros_atari_wait_cells(
    std::span<const std::uint8_t> game, const DeuterosAtariWaitText& text,
    std::span<std::uint8_t> screen) {
    if (game.size() != 0x4800 || screen.size() != 32000
        || to_hex(sha256(game)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || text.id != "deuteros.atari.prompt.please-wait" || text.x != 15 || text.y != 48
        || text.foreground != 1 || text.background != 0) return false;
    auto cursor = static_cast<std::size_t>(text.y) * 4 * 160 + (text.x >> 1U) * 8 + (text.x & 1U);
    for (unsigned cell = 0; cell < 11; ++cell) {
        for (std::size_t row = 0; row < 8; ++row)
            for (std::size_t plane = 0; plane < 4; ++plane)
                screen[cursor + row * 160 + plane * 2] = game[0x11ec + text.background * 8 + plane * 2 + 1];
        cursor += (cursor & 1U) ? 7 : 1;
    }
    return true;
}

[[nodiscard]] inline std::optional<DeuterosAtariWaitText>
project_deuteros_atari_wait_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> payload, std::span<const std::uint8_t> disk, std::string_view language,
    const Translator& translator) {
    if (game.size() != 0x4800 || payload.size() < 0x1fc00 || disk.size() != 0xb4000
        || to_hex(sha256(game)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(payload.first(0x1fc00))) != "9b3f0f7df943d89b909cf65216fa12a7753d7db0f88b8eb4634d27fcd5fcdbc9"
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return std::nullopt;
    constexpr std::size_t start = 0xb3e;
    if (payload[start] != 0x16 || payload[start + 3] != 0x10
        || payload[start + 5] != 0x11 || payload[0xb50] != 0
        || !std::equal(payload.begin() + 0xb45, payload.begin() + 0xb50, disk.begin() + 0x2db45))
        return std::nullopt;
    const auto localized = localize_game_text_at_source(Game::deuteros, Platform::atari_st,
        "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", disk,
        0x2db45, 11, language, translator);
    return DeuterosAtariWaitText{localized.id, localized.displayed_text,
        payload[start + 1], payload[start + 2], payload[start + 4] & 15U, payload[start + 6] & 15U};
}

// The original font can reproduce the admitted English glyphs. Other scripts
// require the host's Unicode renderer. Reject unsupported text without writes.
[[nodiscard]] inline bool draw_deuteros_atari_wait_original(
    std::span<const std::uint8_t> game, const DeuterosAtariWaitText& text,
    std::span<std::uint8_t> screen) {
    if (game.size() != 0x4800 || screen.size() != 32000
        || to_hex(sha256(game)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || text.id != "deuteros.atari.prompt.please-wait" || text.x != 15 || text.y != 48
        || text.foreground != 1 || text.background != 0 || text.displayed_text.size() != 11
        || to_hex(sha256(std::span(reinterpret_cast<const std::uint8_t*>(text.displayed_text.data()),
            text.displayed_text.size()))) != "7ee6da7a2da3a11ced2b9e810f83f0cf7ca0fc84b22af1a3f71526bfefd39e1a")
        return false;
    auto staged = std::array<std::uint8_t, 32000>{};
    std::copy(screen.begin(), screen.end(), staged.begin());
    auto cursor = static_cast<std::size_t>(text.y) * 4 * 160
        + (text.x >> 1U) * 8 + (text.x & 1U);
    for (const unsigned char ch : text.displayed_text) {
        if (ch < 0x20 || ch > 0x7f) return false;
        const auto glyph = static_cast<std::size_t>(0xdb6 + (ch - 0x20) * 8);
        for (std::size_t row = 0; row < 8; ++row) {
            for (std::size_t plane = 0; plane < 4; ++plane) {
                const auto at = cursor + row * 160 + plane * 2;
                if (at >= staged.size()) return false;
                const auto fg = game[0x11ec + text.foreground * 8 + plane * 2 + 1];
                const auto bg = game[0x11ec + text.background * 8 + plane * 2 + 1];
                staged[at] = (game[glyph + row] & fg) | (static_cast<std::uint8_t>(~game[glyph + row]) & bg);
            }
        }
        cursor += (cursor & 1U) ? 7 : 1;
    }
    std::copy(staged.begin(), staged.end(), screen.begin());
    return true;
}

} // namespace eon
