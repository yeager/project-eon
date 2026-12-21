#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

// The $16d message is split by text-position controls in 2200AD4.BIN.
// The live $11 category uses the separately admitted Moon name. Keep each
// source fragment bound to its own token and original screen position.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_assignment_warning_presentation(std::uint64_t generation, unsigned category,
    std::span<const AdmittedGameText> admitted) {
    if (!generation || category != 0x11) return std::nullopt;
    struct Fragment { std::string_view id; std::size_t offset, size; std::uint16_t x, y; };
    constexpr std::array fragments{
        Fragment{"millennium.dos.assignment.colony-ship-for", 0x2819, 15, 176, 96},
        Fragment{"millennium.dos.celestial.11-moon", 0x429, 5, 176, 104},
        Fragment{"millennium.dos.assignment.has", 0x282c, 3, 256, 104},
        Fragment{"millennium.dos.assignment.already-been", 0x2832, 12, 176, 112},
        Fragment{"millennium.dos.assignment.constructed", 0x2841, 14, 176, 120}};
    MillenniumDosF4LabelPresentation view;
    view.generation = generation;
    for (const auto& fragment : fragments) {
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == fragment.id && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == fragment.offset && t.source_size == fragment.size;
        });
        if (token == admitted.end()) return std::nullopt;
        const auto width = static_cast<std::uint16_t>(fragment.size * 16U);
        view.selected_text.push_back({*token, fragment.x, fragment.y, width, 8, width, 12, 7, true});
    }
    return view;
}

} // namespace eon
