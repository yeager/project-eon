#pragma once

#include "game_text_localization.hpp"
#include "platform/sdl_localized_text_overlay.hpp"
#include <stdexcept>

namespace eon {

// The original $14500 glyph writes occupy x=120..207, y=192..199.
// The caller renders the original frame in both modes. A differing translation
// is drawn over precisely those cells, without modifying the source frame.
[[nodiscard]] inline std::optional<SdlLocalizedTextLabel> make_deuteros_wait_overlay(
    const AdmittedGameText& token, std::string_view language, const Translator& translator,
    const std::array<std::uint16_t, 16>& palette) {
    const auto rgba = [](std::uint16_t color) -> std::uint32_t {
        const auto expand = [](unsigned c) { return (c << 5U) | (c << 2U) | (c >> 1U); };
        return (expand((color >> 8U) & 7U) << 24U) | (expand((color >> 4U) & 7U) << 16U)
            | (expand(color & 7U) << 8U) | 255U;
    };
    if (token.id != "deuteros.atari.prompt.please-wait") return std::nullopt;
    try {
        const auto localized = localize_admitted_game_text(Game::deuteros, Platform::atari_st,
            token, language, translator);
        if (localized.displayed_text == token.original_text) return std::nullopt;
        return SdlLocalizedTextLabel{localized.displayed_text, 120, 192, 88, 8,
            rgba(palette[1]), rgba(palette[0])};
    } catch (const std::runtime_error&) {
        // Never expose an untranslated string if the catalog is unavailable.
        return SdlLocalizedTextLabel{{}, 120, 192, 88, 8, 0, rgba(palette[0]), true};
    }
}

} // namespace eon
