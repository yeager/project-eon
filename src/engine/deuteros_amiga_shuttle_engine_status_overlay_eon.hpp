#pragma once

#include "engine/deuteros_amiga_shuttle_crew_overlay_eon.hpp"

namespace eon {

// Localize each independently positioned part of the original status line.
[[nodiscard]] inline bool localize_shuttle_engine_status_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, const DeuterosShuttleFuelEon& label,
    std::uint64_t generation, std::uint64_t expected_generation, std::uint32_t display_base,
    std::span<const AdmittedGameText> admitted, std::string_view language, const Translator& translator,
    RgbColor background, std::uint32_t prefix_color, std::uint32_t status_color) {
    if (!generation || generation != expected_generation || (label.stop_before != 0x30720 && label.stop_before != 0x307fa && label.stop_before != 0x3083a && label.stop_before != 0x30870)
        || label.status_label_position != display_base + 19U * 160U + 2U
        || label.status_position != display_base + 21U * 160U + 2U) return false;
    auto next = surface;
    const auto draw = [&](std::string_view key, unsigned offset, unsigned size, std::string_view canonical,
                          unsigned y, std::uint32_t color) {
        const auto token = std::ranges::find(admitted, key, &AdmittedGameText::id);
        if (token == admitted.end() || token->source_offset != offset || token->source_size != size
            || token->canonical_english != canonical) return false;
        LocalizedGameText localized;
        try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
        catch (const std::runtime_error&) { return false; }
        constexpr unsigned x = 16;
        const unsigned width = size * 8U;
        if (!width || width > 320U-x || y+8U > 200U || localized.displayed_text.empty()
            || next.valid_pixels.size() != 320U*200U || next.color_indices.size() != 320U*200U
            || next.rgba.size() != 320U*200U*4U) return false;
        for (unsigned dy=0;dy<8;++dy) for (unsigned dx=0;dx<width;++dx)
            if (!next.valid_pixels[(y+dy)*320U+x+dx]) return false;
        if (canonical_launcher_language(language) == token->source_language
            || localized.displayed_text == token->original_text) return true;
        for (unsigned dy=0;dy<8;++dy) for (unsigned dx=0;dx<width;++dx) {
            const auto pixel=(y+dy)*320U+x+dx;
            next.color_indices[pixel]=0;
            next.rgba[4U*pixel]=background.red;
            next.rgba[4U*pixel+1U]=background.green;
            next.rgba[4U*pixel+2U]=background.blue;
            next.rgba[4U*pixel+3U]=255;
        }
        next.text_overlays.push_back({localized.displayed_text,x,static_cast<std::uint16_t>(y),
            static_cast<std::uint16_t>(width),8,color});
        next.runtime_memory_checksum ^= 0x9e3779b97f4a7c15ULL + offset;
        return true;
    };
    const auto prefix_key = label.status_label_key;
    if (!draw(prefix_key, label.status_label_source_offset, label.status_label_source_size, "Engine is",
              deuteros_shuttle_overlay_position_eon(19, 2).y, prefix_color)) return false;
    if (!draw(label.status_key, label.status_source_offset, label.status_source_size, "Not Installed",
                deuteros_shuttle_overlay_position_eon(21, 2).y, status_color)) return false;
    surface = std::move(next);
    return true;
}

} // namespace eon
