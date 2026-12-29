#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

// The $16d message is split by text-position controls in 2200AD4.BIN.
// The category is printed between the first and second fragments. Its
// source length advances the native cursor before "has" is printed.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_assignment_warning_presentation(std::uint64_t generation, unsigned category,
    std::span<const AdmittedGameText> admitted) {
    if (!generation || category < 8 || category >= 46) return std::nullopt;
    struct Fragment { std::string_view id; std::size_t offset, size; std::uint16_t x, y; };
    constexpr std::array fragments{
        Fragment{"millennium.dos.assignment.colony-ship-for", 0x2819, 15, 176, 96},
        Fragment{"millennium.dos.assignment.has", 0x282c, 3, 0, 104},
        Fragment{"millennium.dos.assignment.already-been", 0x2832, 12, 176, 112},
        Fragment{"millennium.dos.assignment.constructed", 0x2841, 14, 176, 120}};
    MillenniumDosF4LabelPresentation view;
    view.generation = generation;
    const auto append = [&](const Fragment& fragment, std::uint16_t x) {
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == fragment.id && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == fragment.offset && t.source_size == fragment.size;
        });
        if (token == admitted.end()) return false;
        const auto width = static_cast<std::uint16_t>(fragment.size * 16U);
        view.selected_text.push_back({*token, x, fragment.y, width, 8, width, 12, 7, true});
        return true;
    };
    if (!append(fragments[0], fragments[0].x)) return std::nullopt;
    const auto prefix = std::string("millennium.dos.celestial.")
        + (category < 16 ? "0" : "") + std::to_string(category - 6U) + "-";
    const auto name = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
        return t.id.starts_with(prefix) && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
            && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_size && t.source_size <= 12;
    });
    if (name == admitted.end()) return std::nullopt;
    const auto width = static_cast<std::uint16_t>(name->source_size * 16U);
    view.selected_text.push_back({*name, 176, 104, width, 8, width, 12, 7, true});
    if (!append(fragments[1], static_cast<std::uint16_t>(176U + width))) return std::nullopt;
    for (const auto& fragment : std::span(fragments).subspan(2)) {
        if (!append(fragment, fragment.x)) return std::nullopt;
    }
    return view;
}

[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_assignment_message_presentation(std::uint64_t generation, unsigned message,
    unsigned category, std::span<const AdmittedGameText> admitted) {
    if (message == 0x16d) return millennium_dos_assignment_warning_presentation(generation, category, admitted);
    if (!generation || category < 8 || category >= 46 || (message != 0x16b && message != 0x16f))
        return std::nullopt;
    struct Fragment { std::string_view id; std::size_t offset, size; std::uint16_t x, y; };
    constexpr std::array incomplete{
        Fragment{"millennium.dos.assignment.insufficient-data", 0x27e5, 17, 176, 96},
        Fragment{"millennium.dos.assignment.on", 0x27f9, 3, 176, 104},
        Fragment{"millennium.dos.assignment.exclamation", 0x27fd, 1, 0, 104},
        Fragment{"millennium.dos.assignment.project-aborted", 0x2801, 16, 176, 112}};
    constexpr std::array invalid{
        Fragment{"millennium.dos.assignment.data-analysis-for", 0x2857, 17, 176, 96},
        Fragment{"millennium.dos.assignment.prevents", 0x286c, 8, 0, 104},
        Fragment{"millennium.dos.assignment.colonisation", 0x2877, 13, 176, 112}};
    MillenniumDosF4LabelPresentation view; view.generation = generation;
    std::uint16_t name_end = 176;
    const auto append = [&](const Fragment& f) {
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == f.id && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == f.offset && t.source_size == f.size;
        });
        if (token == admitted.end()) return false;
        const auto width = static_cast<std::uint16_t>(f.size * 16U);
        view.selected_text.push_back({*token, f.x ? f.x : name_end, f.y, width, 8, width, 12, 7, true});
        return true;
    };
    const auto fragments = message == 0x16b ? std::span<const Fragment>(incomplete) : std::span<const Fragment>(invalid);
    if (!append(fragments[0])) return std::nullopt;
    const auto prefix = std::string("millennium.dos.celestial.")
        + (category < 16 ? "0" : "") + std::to_string(category - 6U) + "-";
    const auto name = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
        return t.id.starts_with(prefix) && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
            && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_size && t.source_size <= 12;
    });
    if (name == admitted.end()) return std::nullopt;
    const auto width = static_cast<std::uint16_t>(name->source_size * 16U);
    const std::uint16_t name_x = message == 0x16b ? 224 : 176;
    name_end = static_cast<std::uint16_t>(name_x + width);
    view.selected_text.push_back({*name, name_x, 104, width, 8, width, 12, 7, true});
    for (const auto& fragment : fragments.subspan(1)) if (!append(fragment)) return std::nullopt;
    return view;
}

} // namespace eon
