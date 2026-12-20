#pragma once

#include "engine/millennium_dos_f4_list_drawing.hpp"
#include "game_text_localization.hpp"

#include <algorithm>
#include <array>

namespace eon {

struct MillenniumDosF4Label {
    AdmittedGameText text;
    std::uint16_t x = 0, y = 0, width = 0, height = 0;
    std::uint8_t foreground_index = 0, background_index = 0;
    bool drawn = false;
};

struct MillenniumDosAnalysisPixelPatch {
    std::uint16_t x = 0, y = 0, width = 0, height = 0;
    std::vector<std::uint8_t> pixels;
};

struct MillenniumDosF4LabelPresentation {
    std::uint64_t generation = 0;
    std::vector<MillenniumDosF4Label> labels;
    std::optional<MillenniumDosF4Label> preview;
    bool selection_active = false;
    struct SelectedText {
        AdmittedGameText text;
        std::uint16_t x = 0, y = 0, width = 0, height = 8, visible_width = 0;
        std::uint8_t foreground_index = 0, background_index = 0;
        bool complete = false;
        // The native EG6 draw preserves the framebuffer outside glyph masks.
        bool transparent_background = false;
        // Row-major EGA palette indices before the native text was drawn.
        // Empty for cells without a captured preimage.
        std::vector<std::uint8_t> background_pixels{};
    };
    std::vector<SelectedText> selected_text;
    std::optional<MillenniumDosAnalysisPixelPatch> analysis_digit_patch;
};

// Text cells are detached copies. Counts advance only after native glyph
// writes have been committed; control bytes never contribute to the width.
inline void append_millennium_dos_f4_selected_text(MillenniumDosF4LabelPresentation& view,
    std::span<const AdmittedGameText> admitted, std::uint16_t selected,
    const std::array<std::uint16_t, 4>& indices, const std::array<std::uint16_t, 4>& drawn) {
    if (!selected || selected > view.labels.size() || indices[0] != 0x130) return;
    const auto append = [&](const AdmittedGameText& text, unsigned n, std::uint16_t x, std::uint16_t y,
                            std::uint8_t bg) {
        if (!drawn[n] || drawn[n] > text.source_size || text.source_size > 32) return;
        const auto width = static_cast<std::uint16_t>(text.source_size * 16U);
        view.selected_text.push_back({text, x, y, width, 8, static_cast<std::uint16_t>(drawn[n] * 16U),
            15, bg, drawn[n] == text.source_size});
    };
    const auto by_offset = [&](std::size_t offset, std::size_t size) -> const AdmittedGameText* {
        const auto found = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == offset && text.source_size == size;
        });
        return found == admitted.end() ? nullptr : &*found;
    };
    if (const auto* text = by_offset(5727, 9)) append(*text, 0, 208, 48, 12);
    append(view.labels[selected - 1U].text, 1, 352, 48, 0);
    if (indices[2] == 0x13d) {
        if (const auto* text = by_offset(5964, 16)) append(*text, 2, 208, 56, 0);
        if (const auto* text = by_offset(5981, 15)) append(*text, 3, 208, 64, 0);
    } else if (indices[2] == 0x13e) {
        if (const auto* text = by_offset(5997, 15)) append(*text, 2, 208, 56, 0);
    }
}

// $9e30 draws each $2aa6 record at the positions established by $9dd5.
// Its $0666 argument indexes the $0116 pointer table in 2200AD4.BIN.
// Only already admitted source tokens may describe the resulting text.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_f4_label_metadata(const NativeRuntimeMemory& memory, std::uint16_t game_segment,
    std::uint64_t generation, std::span<const AdmittedGameText> admitted, unsigned drawn_rows,
    bool selection_active = false) {
    if (!game_segment || !generation) return std::nullopt;
    const auto byte = [&](std::uint16_t segment, std::uint16_t at) {
        return memory.read_dos_owned_byte(segment, at);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, at), hi = byte(segment, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto data = word(game_segment, 0x0116);
    const auto state = byte(game_segment, 0xda1e);
    const auto selected = word(game_segment, 0x9726);
    if (!data || !*data || !state || (*state != 7 && *state != 9) || drawn_rows > 38
        || !selected || *selected > 38
        || word(game_segment, 0x972a) != 0x2aa6
        || word(game_segment, 0x972e) != 38 || word(game_segment, 0x9758) != 8
        || word(game_segment, 0x975a) != 8 || word(game_segment, 0x975c) != 10
        || word(game_segment, 0x975e) != 13 || word(game_segment, 0x9760) != 13
        || byte(game_segment, 0x011f) != (selection_active ? 15 : 0)) return std::nullopt;
    MillenniumDosF4LabelPresentation out;
    out.generation = generation;
    out.selection_active = selection_active;
    std::array<bool, 38> seen{};
    for (unsigned i = 0; i < 38; ++i) {
        const auto record = static_cast<std::uint16_t>(0x2aa6U + 0x1cU * i);
        const auto index = word(game_segment, static_cast<std::uint16_t>(record + 2U));
        const auto value = byte(game_segment, static_cast<std::uint16_t>(record + 7U));
        // The list groups bodies by system, so its graphics indices are a
        // permutation of $08–$2d rather than a consecutive sequence.
        if (!index || *index < 8 || *index > 45 || seen[*index - 8U] || !value) return std::nullopt;
        seen[*index - 8U] = true;
        const auto source = word(*data, static_cast<std::uint16_t>(*index * 2U));
        if (!source) return std::nullopt;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == *source && text.source_size == text.original_text.size();
        });
        if (token == admitted.end() || token->source_size > 10 || *source + token->source_size >= 0x10000U)
            return std::nullopt;
        for (std::size_t n = 0; n < token->source_size; ++n)
            if (byte(*data, static_cast<std::uint16_t>(*source + n))
                != static_cast<std::uint8_t>(token->original_text[n])) return std::nullopt;
        if (byte(*data, static_cast<std::uint16_t>(*source + token->source_size)) != 0) return std::nullopt;
        const unsigned color_slot = *value == 0 ? 4U : *value < 100 ? 5U : *value == 100 ? 6U : 0U;
        const auto color = byte(game_segment, static_cast<std::uint16_t>(0x9730U + color_slot));
        if (!color || *color > 15U) return std::nullopt;
        out.labels.push_back({*token, static_cast<std::uint16_t>((5U + 10U * (i / 13U)) * 16U),
            static_cast<std::uint16_t>((8U + i % 13U) * 8U), 160, 8, *color, 0, i < drawn_rows});
    }
    // $a135 draws GX $2f, which clears fourteen cells at (26,0) and
    // selects foreground 14. The selected record is then printed there.
    if (*state == 9 && *selected) {
        out.preview = out.labels[*selected - 1U];
        out.preview->x = 416; out.preview->y = 0; out.preview->width = 224;
        out.preview->foreground_index = 14; out.preview->background_index = 0;
        out.preview->drawn = true;
    }
    return out;
}

} // namespace eon
