#pragma once

#include "engine/deuteros_amiga_news_wait_input_eon.hpp"
#include "engine/deuteros_amiga_earth_city_graphics_service_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitGraphicsEonResult {
    bool accepted = false;
    std::string error;
    bool eon_sprite_updated = false, original_graphics_return_observed = false;
    DeuterosAmigaNewsWaitInputEonResult resumed;
};

// News uses the same $20238 sprite service with display mode 9.
// The input checkpoint must have reached this service after a real release.
[[nodiscard]] inline DeuterosAmigaNewsWaitGraphicsEonResult
advance_deuteros_amiga_news_wait_graphics(const DeuterosAmigaNewsWaitInputEonResult& input,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaNewsWaitGraphicsEonResult result;
    if (!input.accepted || input.original_execution_observed || input.waiting_for_release
        || input.selector_resumed || !input.generation || !input.selection_sequence
        || !input.host_event_count || input.stop_before_address != 0x20238
        || (input.input_word & 3U)) {
        result.error = "Deuteros News graphics lacks its owned released input";
        return result;
    }
    DeuterosAmigaEarthCityInputGateEonResult gate;
    gate.accepted = gate.eon_applied = true;
    gate.generation = input.generation;
    gate.input_word = input.input_word;
    gate.stop_before_address = input.stop_before_address;
    gate.boundary = DeuterosAmigaEarthCityInputBoundary::graphics_service;
    const auto service = deuteros_title_graphics_service_detail::advance(gate, graphics, memory, 9, true);
    if (!service.accepted) { result.error = service.error; return result; }
    result.resumed = input;
    result.resumed.selector_resumed = !(input.input_word & 2U);
    result.resumed.stop_before_address = result.resumed.selector_resumed ? 0x223f0U : 0x223bcU;
    result.eon_sprite_updated = service.eon_sprite_updated;
    result.accepted = true;
    return result;
}

} // namespace eon
