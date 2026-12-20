#pragma once

#include "engine/deuteros_amiga_research_hover_loop_eon.hpp"
#include "engine/deuteros_amiga_research_dispatch_eon.hpp"

namespace eon {

// $40574's empty response loop accepts a later left press. The Research
// selector lies beyond the generic dispatch profile, so resolve its indexed
// target through the separately verified Research path.
[[nodiscard]] inline DeuterosAmigaResearchClickEon
advance_deuteros_amiga_research_hover_action_eon(const DeuterosAmigaResearchHoverLoopEon& loop,
    const DeuterosAmigaResearchSelectorEon& selected, const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit, std::span<const std::uint8_t> stage,
    NativeRuntimeMemory& memory, DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    using namespace deuteros_action_button_detail;
    if (!loop.accepted || !loop.queue_empty || loop.stop_before_address != 0x40574
        || !selected.accepted || !loop.generation || loop.generation != selected.generation
        || loop.selection_sequence != selected.selection.sequence
        || loop.host_event_count != selected.host_event_count
        || selected.selection.selector_identity != 12 || selected.selection.selector_index != 16
        || read(memory, 0x1eed6, 2) != 0
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49"))
        return {false, "Deuteros Research hover action lacks its owned empty-queue continuation", {}, {}, {}};
    return advance_deuteros_amiga_research_selected_click_detail(loop.generation, loop.host_event_count,
        selected.selection, event, input, hit, stage, memory, graphics);
}

} // namespace eon
