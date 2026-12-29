#pragma once

#include "engine/deuteros_amiga_title_planar_patch.hpp"
#include "game_text_localization.hpp"
#include <algorithm>

namespace eon {

// Localize the detached ground-bay label drawn at display + $282.
[[nodiscard]] inline bool localize_shuttle_ground_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, std::uint64_t generation,
    std::uint64_t expected_generation, std::span<const AdmittedGameText> admitted,
    std::string_view language, const Translator& translator, RgbColor background,
    std::uint32_t foreground, std::uint32_t source_language = 0x0c33) {
    if (!generation || generation != expected_generation) return false;
    const auto key = source_language == 0x0c33 ? "deuteros.amiga.shuttle-view.ground"
        : source_language == 0x0d0c ? "deuteros.amiga.shuttle-view.ground-french"
        : source_language == 0x0d22 ? "deuteros.amiga.shuttle-view.ground-german" : "";
    const auto offset = source_language == 0x0c33 ? 0x7846bU : source_language == 0x0d0c ? 0x144e3U : 0x16db1U;
    const auto token = std::ranges::find(admitted, key, &AdmittedGameText::id);
    if (token == admitted.end() || token->source_offset != offset || token->source_size != 14
        || token->canonical_english != "In Ground Bay") return false;
    LocalizedGameText localized;
    try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
    catch (const std::runtime_error&) { return false; }
    constexpr unsigned x = 16, y = 16, width = 112;
    if (surface.valid_pixels.size() != 320U * 200U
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
    surface.text_overlays.push_back({localized.displayed_text, x, y, width, 8, foreground});
    surface.runtime_memory_checksum ^= 0x9e3779b97f4a7c15ULL;
    return true;
}

} // namespace eon
