#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"
#include "engine/millennium_dos_secondary_list_text.hpp"

namespace eon {

// Counts refer to committed glyphs, not scheduled calls. completed_rows
// excludes the row currently being drawn. No $2f pixels are text.
struct MillenniumDosSecondaryListTextProgress {
    unsigned header_glyphs = 0;
    unsigned completed_rows = 0;
    unsigned current_row_glyphs = 0;
};

// Both video modes use the 640-wide presentation coordinates. MCGA writes
// eight physical pixels per glyph in a 320-wide framebuffer, displayed at
// twice the horizontal scale. The $7c12 template positions are shared.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_secondary_list_presentation(const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint64_t generation, std::span<const AdmittedGameText> admitted,
    MillenniumDosSecondaryListTextProgress progress) {
    if (!generation || progress.completed_rows > 38
        || (progress.completed_rows == 38 && progress.current_row_glyphs)
        || (progress.header_glyphs < 19 && (progress.completed_rows || progress.current_row_glyphs)))
        return std::nullopt;
    const auto text = millennium_dos_secondary_list_text(memory, cs, admitted);
    if (!text || progress.header_glyphs > text->header.source_size) return std::nullopt;
    MillenniumDosF4LabelPresentation view;
    view.generation = generation;
    const auto append = [&](const AdmittedGameText& token, unsigned x, unsigned y,
                            unsigned drawn, std::uint8_t foreground) {
        if (drawn > token.source_size || token.source_size > 32) return false;
        if (drawn) {
            const auto width = static_cast<std::uint16_t>(token.source_size * 16U);
            view.selected_text.push_back({token, static_cast<std::uint16_t>(x * 16U),
                static_cast<std::uint16_t>(y * 8U), width, 8,
                static_cast<std::uint16_t>(drawn * 16U), foreground, 0, drawn == token.source_size});
        }
        return true;
    };
    if (!append(text->header, 5, 7, progress.header_glyphs, 15)) return std::nullopt;
    for (unsigned row = 0; row < 38 && row <= progress.completed_rows; ++row) {
        const unsigned drawn = row < progress.completed_rows ? text->rows[row].source_size
            : progress.current_row_glyphs;
        if (!drawn) continue;
        const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x2aadu + row * 0x1cU));
        if (!value) return std::nullopt;
        const unsigned slot = *value == 0 ? 4U : *value < 100 ? 5U : *value == 100 ? 6U : 0U;
        const auto color = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x9730U + slot));
        if (!color || *color > 15 || !append(text->rows[row], 5U + 10U * (row / 13U),
                8U + row % 13U, drawn, *color)) return std::nullopt;
    }
    return view;
}

} // namespace eon
