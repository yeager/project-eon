#pragma once

#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"
#include "engine/deuteros_amiga_research_dispatch_eon.hpp"

namespace eon {

// Research lies just beyond the generic 16-entry dispatch table. The
// callback has already selected it and the hover receipt proves the local
// presentation path. Resolve the separately owned entry before dispatch.
[[nodiscard]] inline DeuterosAmigaResearchClickEon
advance_deuteros_amiga_research_callback_click(
    const DeuterosAmigaHoverHighlightEonCheckpoint& hover,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    std::uint64_t previous_host_event_count,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics) {
    if (!hover.eon_applied || hover.original_execution_observed || !hover.generation
        || hover.generation != hit.generation() || !hover.selection_sequence
        || hover.selection_sequence > selection.sequence || hover.descriptor_row != 0x3fb96
        || hover.stop_before_address != 0x2248c || !previous_host_event_count
        || selection.selector_identity != 12 || selection.selector_index != 16
        || !graphics || graphics->checkpoint().generation != hover.generation) {
        return {false, "Deuteros Research callback lacks its owned hover", {}, {}, {}};
    }
    return advance_deuteros_amiga_research_selected_click_detail(hover.generation,
        previous_host_event_count, selection, event, input, hit, stage, memory, graphics, &button);
}

} // namespace eon
