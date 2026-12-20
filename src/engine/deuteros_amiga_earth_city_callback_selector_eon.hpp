#pragma once

#include "engine/deuteros_amiga_earth_city_after_update_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityCallbackSelectorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleCallbackEonCheckpoint callback;
    DeuterosAmigaCallbackSelectorEonCheckpoint selector;
};

// The installed $20d62 callback initializes the local pointer slots, then
// follows the clear $20a0e branch into $20bf2. Stop before the descriptor
// service at $20c26; the subsequent callback return is still pending.
[[nodiscard]] inline DeuterosAmigaEarthCityCallbackSelectorEonResult
advance_deuteros_amiga_earth_city_callback_selector(
    const DeuterosAmigaEarthCityAfterUpdateEonResult& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityCallbackSelectorEonResult result;
    if (!previous.accepted || !previous.eon_completed || previous.original_execution_observed
        || !previous.generation || !previous.planar.eon_applied
        || previous.planar.original_execution_observed || previous.planar.generation != previous.generation
        || previous.stop_before_address != 0x20d62
        || memory.read_linear_range(0x222aa, 4)
            != std::optional{std::vector<std::uint8_t>{0, 2, 0x0d, 0x62}}) {
        result.error = "Deuteros Earth City callback lacks its owned return or installed target";
        return result;
    }
    constexpr std::string_view scope = "-earth-city";
    auto next = memory;
    const auto callback = advance_deuteros_amiga_nested_title_callback_owned(
        previous.generation, previous.stop_before_address, next, scope);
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
