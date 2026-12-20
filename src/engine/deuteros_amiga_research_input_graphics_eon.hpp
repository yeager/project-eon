#pragma once

#include "engine/deuteros_amiga_earth_city_graphics_service_eon.hpp"
#include "engine/deuteros_amiga_research_action_return_eon.hpp"

namespace eon {

// Research shares the bounded $20238 sprite service with the title dispatcher.
// The receipt remains tied to the same selection and host event.
[[nodiscard]] inline DeuterosAmigaResearchInputWaitEon
advance_deuteros_amiga_research_input_graphics(
    const DeuterosAmigaResearchActionReturnEon& returned,
    const DeuterosAmigaResearchInputWaitEon& input,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaResearchInputWaitEon result;
    if (!returned.accepted || returned.original_execution_observed
        || !input.accepted || input.waiting_for_release || input.stop_before_address != 0x20238
        || !input.generation || input.generation != returned.generation
        || input.generation != graphics.checkpoint().generation
        || !input.selection_sequence || input.selection_sequence != returned.selection_sequence
        || input.host_event_count < returned.host_event_count) {
        result.error = "Deuteros Research sprite return lacks its owned input receipt";
        return result;
    }
    DeuterosAmigaEarthCityInputGateEonResult gate;
    gate.accepted = true;
    gate.eon_applied = true;
    gate.generation = input.generation;
    gate.stop_before_address = input.stop_before_address;
    gate.input_word = input.input_word;
    gate.boundary = DeuterosAmigaEarthCityInputBoundary::graphics_service;
    // $255d6 writes display mode 1. The value 5 at $22d34 identifies
    // the Research action and is independent of the display mode.
    const auto service = deuteros_title_graphics_service_detail::advance(gate, graphics, memory, 1, false);
    if (!service.accepted) {
        result.error = service.error;
        return result;
    }
    result = input;
    result.stop_before_address = service.resumed.stop_before_address;
    return result;
}

} // namespace eon
