#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

// Position controls in the two warning streams delimit these fragments.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_resource_warning_presentation(std::uint64_t generation, unsigned selector, unsigned category,
    std::span<const AdmittedGameText> admitted) {
    if (!generation || (selector != 0x109 && selector != 0x183) || category < 6 || category > 45)
        return std::nullopt;
    struct Fragment { std::string_view id; std::size_t offset, size; std::uint16_t x, y; };
    constexpr std::array power{
        Fragment{"millennium.dos.resource-warning.present-output", 0x1167, 17, 176, 96},
        Fragment{"millennium.dos.resource-warning.base", 0x117c, 4, 0, 104},
        Fragment{"millennium.dos.resource-warning.generator", 0x1183, 16, 176, 112},
        Fragment{"millennium.dos.resource-warning.too-low", 0x1196, 18, 176, 120},
        Fragment{"millennium.dos.resource-warning.refinery", 0x11ab, 13, 176, 128}};
    constexpr std::array population{
        Fragment{"millennium.dos.resource-warning.mining", 0x2a9d, 17, 176, 96},
        Fragment{"millennium.dos.resource-warning.requires", 0x2ab2, 8, 0, 104},
        Fragment{"millennium.dos.resource-warning.at-least", 0x2abd, 11, 176, 112},
        Fragment{"millennium.dos.resource-warning.personnel", 0x2acb, 13, 176, 120}};
    constexpr Fragment prompt{"millennium.dos.resource-warning.prompt", 0x12ac, 19, 176, 136};
    MillenniumDosF4LabelPresentation view;
    view.generation = generation;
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
    const auto ordinal = category - 6U;
    const auto prefix = std::string("millennium.dos.celestial.")
        + (ordinal < 10 ? "0" : "") + std::to_string(ordinal) + "-";
    const auto name = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
        return t.id.starts_with(prefix) && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
            && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_size && t.source_size <= 12;
    });
    if (name == admitted.end()) return std::nullopt;
    name_end = static_cast<std::uint16_t>(176U + name->source_size * 16U);
    const auto append_name = [&] {
        const auto width = static_cast<std::uint16_t>(name->source_size * 16U);
        view.selected_text.push_back({*name, 176, 104, width, 8, width, 12, 7, true});
    };
    if (selector == 0x109) {
        if (!append(power[0])) return std::nullopt;
        append_name();
        for (const auto& f : std::span(power).subspan(1)) if (!append(f)) return std::nullopt;
    } else {
        if (!append(population[0])) return std::nullopt;
        append_name();
        for (const auto& f : std::span(population).subspan(1)) if (!append(f)) return std::nullopt;
    }
    if (!append(prompt)) return std::nullopt;
    return view;
}

} // namespace eon
