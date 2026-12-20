#pragma once

#include "engine/deuteros_amiga_training_graphics_return_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_return_eon.hpp"

namespace eon {

namespace deuteros_training_selector_detail {
[[nodiscard]] inline bool admitted(const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingEntryEonResult& entry,
    const DeuterosAmigaTitleHitSelectionOutcome& selection, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto word = read(memory, 0x1ffd4, 2);
    return entry.accepted && entry.eon_applied && !entry.original_execution_observed
        && input.eon_applied && !input.original_execution_observed && input.selector_resumed
        && !input.waiting_for_release && input.stop_before_address == 0x223f0
        && input.generation && input.generation == entry.generation && entry.host_event_count
        && input.host_event_count >= entry.host_event_count && !(input.input_word & 3U)
        && word && !(*word & 3U) && entry.selection_sequence && selection.sequence > entry.selection_sequence;
}
} // namespace deuteros_training_selector_detail

// The host hit-map service must supply the later selection. The return
// path and changed-highlight path each retain their existing source guards.
[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_training_hover_highlight(const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingEntryEonResult& entry, const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_hover_highlight_detail::advance({input.generation, input.stop_before_address,
        deuteros_training_selector_detail::admitted(input, entry, selection, memory)}, selection, graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaCallbackSelectorReturnEonResult
advance_deuteros_amiga_training_selector_return(const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingEntryEonResult& entry, const DeuterosAmigaTitleHitSelectionOutcome& selection,
    NativeRuntimeMemory& memory) {
    return deuteros_selector_return_detail::advance({input.generation, input.stop_before_address,
        deuteros_training_selector_detail::admitted(input, entry, selection, memory)}, selection, memory);
}

[[nodiscard]] inline DeuterosAmigaCallbackButtonPrefixEonResult
advance_deuteros_amiga_training_button_prefix(const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingEntryEonResult& entry, std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto word = read(memory, 0x1ffd4, 2);
    if (!entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !input.eon_applied || input.original_execution_observed || !input.selector_resumed
        || input.waiting_for_release || input.stop_before_address != 0x223f0
        || !input.generation || input.generation != entry.generation || !input.host_event_count
        || host_event_count <= input.host_event_count || !word || !(*word & 1U)
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory, 0x222c0, 12, "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9"))
        return {false, "Deuteros Training button lacks its later owned input", {}};
    return advance_deuteros_amiga_callback_button_prefix_owned(input.generation, 0x222cc, host_event_count, memory);
}

} // namespace eon
