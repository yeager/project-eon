#pragma once

#include "game_text_localization.hpp"
#include "platform/sdl_localized_text_overlay.hpp"
#include <stdexcept>

namespace eon {

// $1a5f6 prints index 1 before the sidebar label. Its source commands
// clear 30 cells at (0,4), set colors 15/0, and reset the cursor.
[[nodiscard]] inline std::optional<SdlLocalizedTextLabel> make_deuteros_atari_sidebar_overlay(
    const AdmittedGameText& token,std::string_view language,const Translator& translator,
    const std::array<std::uint16_t,16>& palette) {
    if (!token.id.starts_with("deuteros.atari.sidebar.advance-time-")
        && !token.id.starts_with("deuteros.atari.sidebar.production-")
        && !token.id.starts_with("deuteros.atari.sidebar.send-team-to-bay-")
        && !token.id.starts_with("deuteros.atari.sidebar.resource-mining-rig-")
        && !token.id.starts_with("deuteros.atari.sidebar.bay-")
        && !token.id.starts_with("deuteros.atari.teams.assign-")
        && !token.id.starts_with("deuteros.atari.teams.remove-crew-")) return std::nullopt;
    const auto rgba=[](std::uint16_t color) {
        const auto expand=[](unsigned c) { return (c<<5U)|(c<<2U)|(c>>1U); };
        return (expand((color>>8U)&7U)<<24U)|(expand((color>>4U)&7U)<<16U)
            |(expand(color&7U)<<8U)|255U;
    };
    try {
        const auto localized=localize_admitted_game_text(
            Game::deuteros,Platform::atari_st,token,language,translator);
        if (localized.displayed_text==token.original_text) return std::nullopt;
        return SdlLocalizedTextLabel{localized.displayed_text,0,4,240,8,
            rgba(palette[15]),rgba(palette[0])};
    } catch (const std::runtime_error&) {
        return SdlLocalizedTextLabel{{},0,4,240,8,0,rgba(palette[0]),true};
    }
}

} // namespace eon
