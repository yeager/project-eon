#pragma once

#include "engine/deuteros_amiga_earth_city_input_gate_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_return_eon.hpp"

namespace eon {

namespace deuteros_earth_city_selector_detail {
[[nodiscard]] inline bool admitted(const DeuterosAmigaEarthCityInputGateEonResult& gate,
    const NativeRuntimeMemory& memory) {
    const auto word = memory.read_linear_range(0x1ffd4, 2);
    return gate.accepted && gate.eon_applied && !gate.original_execution_observed
        && gate.generation && gate.boundary == DeuterosAmigaEarthCityInputBoundary::selector
        && gate.stop_before_address == 0x223f0 && !(gate.input_word & 3U)
        && word && !((*word)[1] & 3U);
}
} // namespace deuteros_earth_city_selector_detail

// A released Earth City callback reaches the same selector as the title
// callback. Preserve its own provenance when continuing either source branch.
[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_earth_city_hover_highlight(
    const DeuterosAmigaEarthCityInputGateEonResult& gate,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_hover_highlight_detail::advance(
        {gate.generation, gate.stop_before_address,
            deuteros_earth_city_selector_detail::admitted(gate, memory)},
        selection, graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaCallbackSelectorReturnEonResult
advance_deuteros_amiga_earth_city_selector_return(
    const DeuterosAmigaEarthCityInputGateEonResult& gate,
    const DeuterosAmigaTitleHitSelectionOutcome& selection, NativeRuntimeMemory& memory) {
    return deuteros_selector_return_detail::advance(
        {gate.generation, gate.stop_before_address,
            deuteros_earth_city_selector_detail::admitted(gate, memory)}, selection, memory);
}

} // namespace eon
