#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

struct MillenniumDosResearchTextPlacement {
    AdmittedGameText text;
    std::uint16_t cursor = 0, foreground_pointer = 0, background_pointer = 0;
    std::uint8_t foreground_index = 0, background_index = 0;
    std::vector<std::uint8_t> background_pixels;
};

// MCGA's cursor is a linear 320-byte row. Presentation uses the same
// 640-wide coordinates as the EGA view, with each source pixel doubled.
[[nodiscard]] inline std::optional<MillenniumDosResearchTextPlacement>
capture_millennium_dos_mcga_research_text_placement(const NativeRuntimeMemory& memory,
    AdmittedGameText text, std::uint16_t cursor, std::uint8_t foreground, std::uint8_t background) {
    if (!text.source_size || text.source_size != text.original_text.size() || text.source_size > 40
        || foreground > 15 || (cursor % 320U) % 4U
        || static_cast<unsigned>(cursor) + 7U * 320U + text.source_size * 8U > 64000U)
        return std::nullopt;
    const auto normalized = static_cast<std::uint16_t>((cursor / 320U) * 80U + (cursor % 320U) / 4U);
    MillenniumDosResearchTextPlacement out{std::move(text), normalized, foreground, background,
        foreground, static_cast<std::uint8_t>(background <= 15 ? background : 0), {}};
    for (unsigned row = 0; row < 8; ++row) for (unsigned col = 0; col < out.text.source_size * 8U; ++col) {
        const auto pixel = memory.read_dos_owned_byte(0xa000, static_cast<std::uint16_t>(cursor + row * 320U + col));
        if (!pixel) return std::nullopt;
        out.background_pixels.push_back(*pixel);
        out.background_pixels.push_back(*pixel);
    }
    return out;
}

// Capture the EGA preimage before the first glyph of this source range.
// EG6 AH=2 preserves existing pixels outside its glyph mask. The $798
// background pointer refers to driver data and is never a palette index.
[[nodiscard]] inline std::optional<MillenniumDosResearchTextPlacement>
capture_millennium_dos_research_text_placement(const NativeRuntimeMemory& memory,
    std::uint16_t driver_segment, AdmittedGameText text, std::uint16_t cursor,
    std::uint16_t foreground, std::uint16_t background) {
    if (!driver_segment || !text.source_size || text.source_size != text.original_text.size()
        || text.source_size > 40 || foreground < 0x608 || foreground > 0x680
        || (foreground - 0x608U) % 8U || (background != 0x798
            && (background < 0x608 || background > 0x680 || (background - 0x608U) % 8U)))
        return std::nullopt;
    const unsigned width = static_cast<unsigned>(text.source_size) * 16U;
    // EG6 writes words into a linear 80-byte aperture. A glyph run may
    // cross the right edge, continuing at byte zero of the next scanline.
    if (static_cast<unsigned>(cursor) + 7U * 80U + width / 8U > 16000U)
        return std::nullopt;
    const auto palette = [&](std::uint16_t pointer) -> std::optional<std::uint8_t> {
        std::uint8_t index = 0;
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto lo = memory.read_dos_owned_byte(driver_segment,
                static_cast<std::uint16_t>(pointer + plane * 2U));
            const auto hi = memory.read_dos_owned_byte(driver_segment,
                static_cast<std::uint16_t>(pointer + plane * 2U + 1U));
            if (!lo || !hi || *lo != *hi || (*lo != 0 && *lo != 0xff)) return std::nullopt;
            if (*lo) index |= static_cast<std::uint8_t>(1U << plane);
        }
        return index;
    };
    const auto fg = palette(foreground);
    const auto bg = background == 0x798 ? std::optional<std::uint8_t>{0} : palette(background);
    if (!fg || !bg) return std::nullopt;
    MillenniumDosResearchTextPlacement out{std::move(text), cursor, foreground, background, *fg, *bg, {}};
    out.background_pixels.reserve(width * 8U);
    for (unsigned row = 0; row < 8; ++row) {
        for (unsigned col = 0; col < width / 8U; ++col) {
            std::array<std::optional<std::uint8_t>, 4> planes;
            for (unsigned plane = 0; plane < 4; ++plane) {
                planes[plane] = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), cursor + row * 80U + col});
                if (!planes[plane]) return std::nullopt;
            }
            for (unsigned bit = 0; bit < 8; ++bit) {
                std::uint8_t index = 0;
                for (unsigned plane = 0; plane < 4; ++plane)
                    index |= static_cast<std::uint8_t>(((*planes[plane] >> (7U - bit)) & 1U) << plane);
                out.background_pixels.push_back(index);
            }
        }
    }
    return out;
}

// All placements are complete because the executor publishes only a
// successful draw. Reject malformed or unregistered tokens atomically.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_research_presentation(std::uint64_t generation,
    std::span<const MillenniumDosResearchTextPlacement> placements) {
    if (!generation || placements.size() > 1024) return std::nullopt;
    MillenniumDosF4LabelPresentation view;
    view.generation = generation;
    for (const auto& p : placements) {
        const auto definitions = game_text_definitions();
        const auto def = std::ranges::find_if(definitions, [&](const GameTextDefinition& d) {
            return d.game == Game::millennium && d.platform == Platform::dos && d.id == p.text.id
                && ((d.source_leaf == "2200AD4.BIN" && d.source_sha256
                    == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
                    || (d.source_leaf == "2200AD.EXE" && d.source_sha256
                    == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
                    && (d.id == "millennium.dos.target-preview.years" || d.id == "millennium.dos.target-preview.days"
                        || d.id == "millennium.dos.target-preview.hours")))
                && d.source_language == "en" && d.source_leaf == p.text.source_leaf
                && d.source_sha256 == p.text.source_sha256 && d.source_language == p.text.source_language
                && d.source_offset == p.text.source_offset && d.source_size == p.text.source_size
                && d.original_text == p.text.original_text && d.canonical_english == p.text.canonical_english;
        });
        const unsigned x = (p.cursor % 80U) * 8U, y = p.cursor / 80U;
        if (def == definitions.end() || !p.text.source_size || p.text.source_size > 40
            || p.text.original_text.size() != p.text.source_size || p.foreground_index > 15
            || p.background_index > 15) return std::nullopt;
        const auto width = static_cast<unsigned>(p.text.source_size) * 16U;
        if (static_cast<unsigned>(p.cursor) + 7U * 80U + width / 8U > 16000U
            || p.background_pixels.size() != width * 8U)
            return std::nullopt;
        view.selected_text.push_back({p.text, static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y),
            static_cast<std::uint16_t>(width), 8, static_cast<std::uint16_t>(width),
            p.foreground_index, p.background_index, true, true, p.background_pixels});
    }
    return view;
}

} // namespace eon
