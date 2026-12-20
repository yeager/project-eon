#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

// Each label is a separate, hash-addressed string in the English DOS bank.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_resource_presentation(const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::span<const AdmittedGameText> admitted) {
    if (!sequence.generation || !sequence.eon_owned || sequence.original_execution_observed
        || !sequence.map_navigation || !sequence.map_resource_panel
        || sequence.resource_foreground > 15) return std::nullopt;
    struct Label { std::string_view key; std::uint16_t offset, size; };
    constexpr std::array<Label, 15> labels{{
        {"millennium.dos.resources.hydrogen", 0xeef, 8}, {"millennium.dos.resources.oxygen", 0xef8, 6},
        {"millennium.dos.resources.water", 0xeff, 5}, {"millennium.dos.resources.nitrogen", 0xf05, 8},
        {"millennium.dos.resources.methane", 0xf0e, 7}, {"millennium.dos.resources.sulphur", 0xf16, 7},
        {"millennium.dos.resources.titanium", 0xf1e, 8}, {"millennium.dos.resources.aluminium", 0xf27, 9},
        {"millennium.dos.resources.copper", 0xf31, 6}, {"millennium.dos.resources.silica", 0xf38, 6},
        {"millennium.dos.planet.material-iron", 0xf3f, 4}, {"millennium.dos.resources.silver", 0xf44, 6},
        {"millennium.dos.resources.chromium", 0xf4b, 8}, {"millennium.dos.resources.platinum", 0xf54, 8},
        {"millennium.dos.resources.uranium", 0xf5d, 7}
    }};
    MillenniumDosF4LabelPresentation view;
    view.generation = sequence.generation;
    for (unsigned i = 0; i < labels.size(); ++i) {
        const auto drawn = sequence.resource_drawn[i];
        if (!drawn) continue;
        const auto& label = labels[i];
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.id == label.key && text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == label.offset && text.source_size == label.size
                && text.original_text.size() == label.size;
        });
        const auto width = static_cast<std::uint16_t>(label.size * 16U);
        if (drawn > label.size || token == admitted.end() || sequence.resource_background[i].size() != width * 8U)
            return std::nullopt;
        view.selected_text.push_back({*token, 320, static_cast<std::uint16_t>((6U + i) * 8U),
            width, 8, static_cast<std::uint16_t>(drawn * 16U), sequence.resource_foreground, 0,
            drawn == label.size, true, sequence.resource_background[i]});
    }
    if (sequence.resource_status_drawn) {
        const bool on = sequence.resource_status_index == 0xc4;
        if (!on && sequence.resource_status_index != 0xc5) return std::nullopt;
        const unsigned size = on ? 2U : 3U, offset = on ? 0xc6fU : 0xc79U;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.id == (on ? "millennium.dos.resources.on" : "millennium.dos.resources.off")
                && text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == offset && text.source_size == size && text.original_text.size() == size;
        });
        if (sequence.resource_status_drawn > size || sequence.resource_status_foreground > 15
            || token == admitted.end() || sequence.resource_status_background.size() != size * 16U * 8U)
            return std::nullopt;
        view.selected_text.push_back({*token, 64, static_cast<std::uint16_t>(on ? 64 : 40),
            static_cast<std::uint16_t>(size * 16U), 8,
            static_cast<std::uint16_t>(sequence.resource_status_drawn * 16U),
            sequence.resource_status_foreground, 0, sequence.resource_status_drawn == size, true,
            sequence.resource_status_background});
    }
    return view;
}

} // namespace eon
