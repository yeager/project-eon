#pragma once

#include "deuteros_amiga_earth_zoom_panel_eon.hpp"
#include "engine/deuteros_amiga_earth_city_callback_selector_eon.hpp"

namespace eon {

// $32460 jumps to $20cee after the panel copy. Its $222aa target is
// the same $20d62 callback used by the Earth City entry path.
[[nodiscard]] inline DeuterosAmigaEarthCityCallbackSelectorEonResult
advance_deuteros_amiga_earth_zoom_callback_selector(
    const DeuterosAmigaEarthZoomPanelEon& panel, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaEarthCityCallbackSelectorEonResult result;
    if (!panel.accepted || !panel.eon_rendered || panel.original_execution_observed
        || !panel.generation || !panel.host_event_count || panel.stop_before_address != 0x20d62
        || panel.installed_map != 0x216ec || panel.installed_callback != 0x20d62
        || read(memory, 0x222b2, 4) != 0x216ec || read(memory, 0x222aa, 4) != 0x20d62) {
        result.error = "Earth zoom callback lacks its owned panel or installed target";
        return result;
    }
    constexpr std::string_view scope = "-earth-city";
    auto next = memory;
    const auto callback = advance_deuteros_amiga_nested_title_callback_owned(
        panel.generation, panel.stop_before_address, next, scope);
    if (!callback.accepted) { result.error = callback.error; return result; }
    const auto selector = advance_deuteros_amiga_callback_selector_owned(
        callback.checkpoint.generation, callback.checkpoint.stop_before_address, next, scope);
    if (!selector.accepted) { result.error = selector.error; return result; }
    result.callback = callback.checkpoint;
    result.selector = selector.checkpoint;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
