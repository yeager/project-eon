#pragma once

#include "engine/deuteros_amiga_shuttle_cargo_overlay_eon.hpp"

namespace eon {

[[nodiscard]] inline bool localize_shuttle_eta_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, const DeuterosShuttleFuelEon& label,
    std::uint64_t generation, std::uint64_t expected_generation, std::uint32_t display_base,
    std::span<const AdmittedGameText> admitted, std::string_view language, const Translator& translator,
    RgbColor background, std::uint32_t color) {
    if (!generation || generation != expected_generation || (label.stop_before != 0x3083a && label.stop_before != 0x30870)
        || label.eta_position != display_base + 22U*160U + 16U) return false;
    const auto token = std::ranges::find(admitted, label.eta_key, &AdmittedGameText::id);
    if (token == admitted.end() || token->source_offset != label.eta_source_offset
        || token->source_size != 4 || token->canonical_english != "ETA:") return false;
    LocalizedGameText localized;
    try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
    catch (const std::runtime_error&) { return false; }
    if (localized.displayed_text.empty() || surface.valid_pixels.size() != 320U*200U
        || surface.color_indices.size() != 320U*200U || surface.rgba.size() != 320U*200U*4U) return false;
    constexpr auto position = deuteros_shuttle_overlay_position_eon(22, 32);
    constexpr unsigned x=position.x, y=position.y, width=32;
    for (unsigned dy=0;dy<8;++dy) for(unsigned dx=0;dx<width;++dx)
        if (!surface.valid_pixels[(y+dy)*320U+x+dx]) return false;
    if (canonical_launcher_language(language) == token->source_language
        || localized.displayed_text == token->original_text) return true;
    for (unsigned dy=0;dy<8;++dy) for(unsigned dx=0;dx<width;++dx) {
        const auto pixel=(y+dy)*320U+x+dx;
        surface.color_indices[pixel]=0;
        surface.rgba[4U*pixel]=background.red; surface.rgba[4U*pixel+1U]=background.green;
        surface.rgba[4U*pixel+2U]=background.blue; surface.rgba[4U*pixel+3U]=255;
    }
    surface.text_overlays.push_back({localized.displayed_text,x,y,width,8,color});
    surface.runtime_memory_checksum ^= 0x9e3779b97f4a7c15ULL + label.eta_source_offset;
    return true;
}

} // namespace eon
