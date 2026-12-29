#pragma once

#include "engine/millennium_dos_f4_list_drawing.hpp"
#include "game_text_localization.hpp"

#include <algorithm>
#include <array>

namespace eon {

// The $9dd5 caller draws $b7 and then the $0666 names indexed by the
// graphics field in each $2aa6 record. Record order is not bank order.
// This describes text identity only. The caller owns draw progress, geometry
// and palette, including the distinction between EGA and MCGA.
struct MillenniumDosSecondaryListText {
    AdmittedGameText header;
    std::array<AdmittedGameText, 38> rows;
};

[[nodiscard]] inline std::optional<MillenniumDosSecondaryListText>
millennium_dos_secondary_list_text(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const AdmittedGameText> admitted) {
    if (!cs || memory.read_dos_owned_byte(cs, 0xda13) != 6
        || detail::millennium_f4_draw_word(memory, cs, 0x972a) != 0x2aa6
        || detail::millennium_f4_draw_word(memory, cs, 0x972e) != 38) return std::nullopt;
    const auto bank = detail::millennium_f4_draw_word(memory, cs, 0x0116);
    if (!bank || !*bank) return std::nullopt;
    const auto token = [&](unsigned index, bool header) -> const AdmittedGameText* {
        const auto pointer = detail::millennium_f4_draw_word(memory, *bank,
            static_cast<std::uint16_t>(index * 2U));
        if (!pointer) return nullptr;
        const unsigned start = static_cast<unsigned>(*pointer) + (header ? 2U : 0U);
        if (header && (*pointer != 0xb4e || memory.read_dos_owned_byte(*bank, *pointer) != 0x11
            || memory.read_dos_owned_byte(*bank, static_cast<std::uint16_t>(*pointer + 1U)) != 0))
            return nullptr;
        const auto found = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == start && text.source_size == text.original_text.size()
                && (header ? text.id == "millennium.dos.secondary.build-sios-for"
                           : text.id.starts_with("millennium.dos.celestial."));
        });
        if (found == admitted.end() || !found->source_size || found->source_size > (header ? 19U : 10U)
            || start + found->source_size >= 0x10000U) return nullptr;
        for (std::size_t n = 0; n < found->source_size; ++n)
            if (memory.read_dos_owned_byte(*bank, static_cast<std::uint16_t>(start + n))
                != static_cast<std::uint8_t>(found->original_text[n])) return nullptr;
        if (memory.read_dos_owned_byte(*bank, static_cast<std::uint16_t>(start + found->source_size)) != 0)
            return nullptr;
        return &*found;
    };
    const auto* header = token(0xb7, true);
    if (!header || header->source_size != 19) return std::nullopt;
    MillenniumDosSecondaryListText out;
    out.header = *header;
    std::array<bool, 38> seen{};
    for (unsigned row = 0; row < out.rows.size(); ++row) {
        const auto index = detail::millennium_f4_draw_word(memory, cs,
            static_cast<std::uint16_t>(0x2aa8U + row * 0x1cU));
        if (!index || *index < 8 || *index > 45 || seen[*index - 8U]) return std::nullopt;
        seen[*index - 8U] = true;
        const auto* text = token(*index, false);
        if (!text) return std::nullopt;
        out.rows[row] = *text;
    }
    return out;
}

} // namespace eon
