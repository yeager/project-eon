#pragma once

#include "engine/deuteros_amiga_shuttle_engine_status_overlay_eon.hpp"

namespace eon {

[[nodiscard]] inline bool localize_shuttle_cargo_overlay_eon(
    DeuterosAmigaTitlePlanarSurfaceSnapshot& surface, const DeuterosShuttleFuelEon& label,
    std::uint64_t generation, std::uint64_t expected_generation, std::uint32_t display_base,
    std::span<const AdmittedGameText> admitted, std::string_view language, const Translator& translator,
    RgbColor background, std::uint32_t cargo_color, std::uint32_t free_color) {
    if (!generation || generation != expected_generation || (label.stop_before != 0x307fa && label.stop_before != 0x3083a && label.stop_before != 0x30870)
        || label.cargo_position != display_base + 0x150U || label.free_position != display_base + 0x290U)
        return false;
    auto next = surface;
    const auto draw = [&](std::string_view key, unsigned offset, unsigned size, std::string_view canonical,
                          DeuterosShuttleOverlayPositionEon position, std::uint32_t color) {
        const unsigned x = position.x, y = position.y;
        const auto token = std::ranges::find(admitted, key, &AdmittedGameText::id);
        if (token == admitted.end() || token->source_offset != offset || token->source_size != size
            || token->canonical_english != canonical) return false;
        LocalizedGameText localized;
        try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, *token, language, translator); }
        catch (const std::runtime_error&) { return false; }
        const unsigned width=size*8U;
        if (!width || width > 192U || y+8U > 200U || localized.displayed_text.empty()
            || next.valid_pixels.size()!=320U*200U || next.color_indices.size()!=320U*200U
            || next.rgba.size()!=320U*200U*4U) return false;
        for(unsigned dy=0;dy<8;++dy) for(unsigned dx=0;dx<width;++dx)
            if (!next.valid_pixels[(y+dy)*320U+x+dx]) return false;
        if (canonical_launcher_language(language)==token->source_language
            || localized.displayed_text==token->original_text) return true;
        for(unsigned dy=0;dy<8;++dy) for(unsigned dx=0;dx<width;++dx) {
            const auto pixel=(y+dy)*320U+x+dx;
            next.color_indices[pixel]=0;
            next.rgba[4U*pixel]=background.red; next.rgba[4U*pixel+1U]=background.green;
            next.rgba[4U*pixel+2U]=background.blue; next.rgba[4U*pixel+3U]=255;
        }
        next.text_overlays.push_back({localized.displayed_text,static_cast<std::uint16_t>(x),static_cast<std::uint16_t>(y),
            static_cast<std::uint16_t>(width),8,color});
        next.runtime_memory_checksum ^= 0x9e3779b97f4a7c15ULL + offset;
        return true;
    };
    if (!draw(label.cargo_key, label.cargo_source_offset, label.cargo_source_size, "Cargo:",
              deuteros_shuttle_overlay_position_eon(2, 16), cargo_color)
        || !draw(label.free_key,label.free_source_offset,label.free_source_size,"free",
                 deuteros_shuttle_overlay_position_eon(4, 16),free_color)) return false;
    surface=std::move(next);
    return true;
}

} // namespace eon
