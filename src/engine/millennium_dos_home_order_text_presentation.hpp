#pragma once

#include "engine/millennium_dos_home_order_text.hpp"
#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

// $3b sets foreground $0f, background $00, and position (0,0).
// Its repeat command clears 25 cells and its final position command
// restores (0,0). The following $0666 prints the object name there.
// Only committed glyphs contribute to the visible width.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_home_order_text_presentation(const MillenniumDosHomeOrderTextCursor& cursor,
    std::span<const AdmittedGameText> admitted) {
    const auto& caller = cursor.caller;
    const auto& stream = cursor.stream;
    if (!caller.generation || !caller.game_segment || !caller.eon_owned
        || caller.original_execution_observed || !caller.map_navigation
        || caller.next_instruction != 0xaec5 || caller.next_target != 0x0666
        || (cursor.index != 0x42 && cursor.index != 0x47) || caller.ax != cursor.index
        || stream.generation != caller.generation || stream.game_segment != caller.game_segment
        || !stream.eon_owned || stream.original_execution_observed || !stream.map_navigation
        || stream.next_instruction != 0x067b || stream.next_target != 0x05f7
        || !stream.helper_segment || stream.remaining != 1 || stream.stream_call_depth
        || stream.ax != caller.ax || stream.helper_offset < cursor.start || stream.helper_offset > cursor.end)
        return std::nullopt;
    const bool probe = cursor.index == 0x42;
    const std::string_view key = probe ? "millennium.dos.research-project.probe"
                                       : "millennium.dos.research-project.sios";
    const unsigned offset = probe ? 0x5cfU : 0x5fbU, size = probe ? 6U : 9U;
    if (cursor.start != offset || cursor.end != offset + size) return std::nullopt;
    const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
        return text.id == key && text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
            && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && text.source_offset == offset && text.source_size == size && text.original_text.size() == size;
    });
    if (token == admitted.end()) return std::nullopt;
    MillenniumDosF4LabelPresentation view;
    view.generation = caller.generation;
    const unsigned drawn = stream.helper_offset - cursor.start;
    if (drawn) view.selected_text.push_back({*token, 0, 0, static_cast<std::uint16_t>(size * 16U), 8,
        static_cast<std::uint16_t>(drawn * 16U), 15, 0, drawn == size});
    return view;
}

} // namespace eon
