#pragma once

#include "engine/deuteros_amiga_mode_six_panel_eon.hpp"

namespace eon {

// $327e6 records the assignment and $327ec jumps to $324f6. The
// Earth-planet branch redraws the four now-empty bays and returns at $326c6.
[[nodiscard]] inline DeuterosAmigaModeSixPanelEon
advance_deuteros_amiga_mode_six_selected_redraw(const DeuterosAmigaBaySelectionEon& selection,
    const DeuterosAmigaModeSixPanelEon& previous, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaModeSixPanelEon out;
    if (!selection.accepted || selection.generation != graphics.generation || selection.team != 2
        || selection.slot != 1 || selection.host_event_count <= previous.host_event_count
        || !previous.accepted || previous.stop_before_address != 0x326c6
        || previous.generation != selection.generation || previous.bay_labels[0] != 0x92
        || read(memory, 0x19dc6, 2) != 2 || read(memory, 0x19e0a, 4) != 0
        || read(memory, 0x19e0e, 4) != 0 || read(memory, 0x197ca, 2) != 0x4103
        || read(memory, 0x197d0, 2) != ((read(memory, 0x19d48, 1).value_or(0xffU) << 8U) | 1U)
        || read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e06, 1) != 0
        || read(memory, 0x19d16, 4) != 0x19d84 || read(memory, 0x19d30, 4) != 0
        || read(memory, 0x31870, 1) != 0 || read(memory, 0x1c33a, 1) != 1
        || read(memory, 0x20a12, 1) != 0 || read(memory, 0x3f752, 1) != 0
        || !matches(memory, 0x324f6, 0x1d2, "598d3dd84496ea4c72b2fe81bf88a73c9c36d37612591be90a83c1336be08d9d")
        || !matches(memory, 0x31aec, 0x2dc, "47fd92187aa6c4bcbd27256a03f39904fb770b566bd2c1c0ca82162db8a8d3fc")) {
        out.error = "Mode-6 redraw lacks the owned selected Earth team or source";
        return out;
    }
    auto next = memory;
    const auto prefix = draw_deuteros_amiga_mode_six_view(selection.generation, previous.selection_sequence,
        selection.host_event_count, true, graphics, next);
    if (!prefix.accepted) { out.error = prefix.error; return out; }
    const auto numeric = advance_deuteros_amiga_mode_six_empty_numeric(prefix, graphics, next);
    if (!numeric.accepted) { out.error = numeric.error; return out; }
    out = advance_deuteros_amiga_mode_six_paused_panel(numeric, graphics, next, &selection);
    if (out.accepted) memory = std::move(next);
    return out;
}

} // namespace eon
