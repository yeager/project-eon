#pragma once

#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"
#include "engine/deuteros_amiga_title_planar_patch.hpp"
#include "game_text_localization.hpp"
#include <algorithm>

namespace eon {

// Localize only the detached presentation. The native glyph writes and the
// admitted source token remain unchanged.
[[nodiscard]] inline bool localize_shuttle_planet_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, const DeuterosShuttlePlanetTextEon& text,
    std::uint64_t generation, std::uint64_t expected_generation, std::uint32_t display_base,
    std::span<const AdmittedGameText> admitted, std::string_view language, const Translator& translator,
    RgbColor background, std::uint32_t foreground) {
    const bool planet=text.index==0 && (text.stop_before==0x20b18 || text.stop_before==0x30694
        || text.stop_before==0x223e4)
        && text.source_size==4;
    const bool shuttle=text.index==0x13 && text.stop_before==0x223e4 && text.source_size==8;
    if (!generation || generation != expected_generation || (!planet && !shuttle) || !text.glyph_count
        || text.position < display_base) return false;
    const auto token = std::ranges::find(admitted, text.text_key, &AdmittedGameText::id);
    if (token == admitted.end() || token->source_offset != text.source_offset
        || token->source_size != text.source_size
        || token->canonical_english != (shuttle ? "Shuttle" : "Earth")) return false;
    LocalizedGameText localized;
    try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
    catch (const std::runtime_error&) { return false; }
    const auto offset = text.position - display_base;
    const auto x = (offset % 40U) * 8U, y = offset / 40U, width = text.glyph_count * 8U;
    if (offset >= 0x1f40U || text.glyph_count > 8 || x + width > 320U || y + 8U > 200U
        || surface.valid_pixels.size() != 320U * 200U
        || surface.color_indices.size() != 320U * 200U || surface.rgba.size() != 320U * 200U * 4U
        || localized.displayed_text.empty()) return false;
    for (unsigned dy = 0; dy < 8; ++dy)
        for (unsigned dx = 0; dx < width; ++dx)
            if (!surface.valid_pixels[(y + dy) * 320U + x + dx]) return false;
    if (canonical_launcher_language(language) == token->source_language
        || localized.displayed_text == token->original_text) return true;
    for (unsigned dy = 0; dy < 8; ++dy)
        for (unsigned dx = 0; dx < width; ++dx) {
            const auto pixel = (y + dy) * 320U + x + dx;
            surface.color_indices[pixel] = 0;
            surface.rgba[4U * pixel] = background.red;
            surface.rgba[4U * pixel + 1U] = background.green;
            surface.rgba[4U * pixel + 2U] = background.blue;
            surface.rgba[4U * pixel + 3U] = 255;
        }
    surface.text_overlays.push_back({localized.displayed_text, static_cast<std::uint16_t>(x),
        static_cast<std::uint16_t>(y), static_cast<std::uint16_t>(width), 8, foreground});
    surface.runtime_memory_checksum ^= 0x9e3779b97f4a7c15ULL + text.position;
    return true;
}
} // namespace eon
