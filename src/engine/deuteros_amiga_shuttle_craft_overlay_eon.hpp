#pragma once

#include "engine/deuteros_amiga_title_planar_patch.hpp"
#include "game_text_localization.hpp"
#include <algorithm>

namespace eon {

// The indexed shuttle caller draws the resident name at display + $142.
// Only the detached presentation changes. The admitted resident bytes and
// native planar pixels remain available to Original and subsequent actions.
[[nodiscard]] inline bool localize_shuttle_craft_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, std::uint64_t generation,
    std::uint64_t expected_generation, std::span<const AdmittedGameText> admitted,
    std::string_view language, const Translator& translator, RgbColor background,
    std::uint32_t foreground) {
    if (!generation || generation != expected_generation) return false;
    const auto token = std::ranges::find(admitted, "deuteros.amiga.shuttle-view.craft", &AdmittedGameText::id);
    if (token == admitted.end() || token->source_offset != 0x7746c || token->source_size != 13
        || token->canonical_english != "Shuttle Craft") return false;
    LocalizedGameText localized;
    try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
    catch (const std::runtime_error&) { return false; }
    constexpr unsigned x = 2U * 8U, y = 8U, width = 13U * 8U;
    if (surface.valid_pixels.size() != 320U * 200U
        || surface.color_indices.size() != 320U * 200U || surface.rgba.size() != 320U * 200U * 4U
        || localized.displayed_text.empty()) return false;
    for (unsigned dy = 0; dy < 8; ++dy)
        for (unsigned dx = 0; dx < width; ++dx)
            if (!surface.valid_pixels[(y + dy) * 320U + x + dx]) return false;
    if (localized.displayed_text == token->original_text) return true;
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
    surface.runtime_memory_checksum ^= 0x51ed270b6d5f3a29ULL;
    return true;
}

} // namespace eon
