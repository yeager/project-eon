#pragma once

#include "engine/deuteros_amiga_shuttle_fuel_eon.hpp"
#include "engine/deuteros_amiga_title_planar_patch.hpp"
#include "engine/deuteros_amiga_shuttle_overlay_position_eon.hpp"
#include "game_text_localization.hpp"
#include <algorithm>

namespace eon {

[[nodiscard]] inline bool localize_shuttle_fuel_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, const DeuterosShuttleFuelEon& label,
    std::uint64_t generation, std::uint64_t expected_generation, std::uint32_t display_base,
    std::span<const AdmittedGameText> admitted, std::string_view language, const Translator& translator,
    RgbColor background, std::uint32_t foreground) {
    if (!generation || generation != expected_generation || label.position != display_base + 0x5a2U)
        return false;
    const auto token = std::ranges::find(admitted, label.text_key, &AdmittedGameText::id);
    if (token == admitted.end() || token->source_offset != label.source_offset
        || token->source_size != label.source_size || token->canonical_english != "Fuel:") return false;
    LocalizedGameText localized;
    try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
    catch (const std::runtime_error&) { return false; }
    constexpr auto position = deuteros_shuttle_overlay_position_eon(9, 2);
    const unsigned x = position.x, y = position.y, width = (label.source_size == 9 ? 9U :
        label.text_key == "deuteros.amiga.shuttle-view.fuel-french" ? 6U : 5U) * 8U;
    if ((label.source_size != 5 && label.source_size != 9)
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
    surface.text_overlays.push_back({localized.displayed_text, x, y,
        static_cast<std::uint16_t>(width), 8, foreground});
    surface.runtime_memory_checksum ^= 0x9e3779b97f4a7c15ULL + label.position;
    return true;
}

} // namespace eon
