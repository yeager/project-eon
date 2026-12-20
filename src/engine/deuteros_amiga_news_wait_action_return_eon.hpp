#pragma once

#include "engine/deuteros_amiga_news_wait_dispatch_eon.hpp"
#include "engine/deuteros_amiga_earth_city_right_return_eon.hpp"
#include "engine/deuteros_amiga_news_mode_return_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitActionReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0, selection_sequence = 0;
    std::uint32_t stop_before_address = 0;
    bool eon_graphics_completed = false, original_execution_observed = false;
    std::optional<DeuterosAmigaNewsModeReturnEonResult> mode;
};

// The zero pointer at $222a2 calls $36a8c. The shared virtual sprite
// service may return to $223de only when the live input bit is clear.
// The other branch and nonzero indirect targets remain explicit boundaries.
[[nodiscard]] inline DeuterosAmigaNewsWaitActionReturnEonResult
advance_deuteros_amiga_news_wait_action_return(
    const DeuterosAmigaNewsWaitDispatchEonResult& dispatch,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaNewsWaitActionReturnEonResult result;
    if (!dispatch.accepted || !dispatch.action_pending || dispatch.selector_ready
        || dispatch.original_execution_observed || !dispatch.generation
        || !dispatch.selection_sequence || !dispatch.host_event_count) {
        result.error = "Deuteros News action return lacks its owned dispatch";
        return result;
    }
    auto next = memory;
    auto next_graphics = graphics;
    const auto fallback = deuteros_right_fallback_detail::advance(dispatch, next_graphics, next);
    if (!fallback.accepted) { result.error = fallback.error; return result; }
    result.generation = dispatch.generation;
    result.host_event_count = dispatch.host_event_count;
    result.selection_sequence = dispatch.selection_sequence;
    result.stop_before_address = fallback.stop_before_address;
    result.eon_graphics_completed = fallback.eon_graphics_completed;
    if (fallback.stop_before_address == 0x223de) {
        const auto mode = advance_deuteros_amiga_news_mode_return(
            {dispatch.generation, dispatch.host_event_count, 0x223de, true, false},
            next_graphics.checkpoint(), next);
        if (!mode.accepted) { result.error = mode.error; return result; }
        result.mode = mode;
        result.stop_before_address = mode.stop_before_address;
    }
    result.accepted = true;
    memory = std::move(next);
    graphics = std::move(next_graphics);
    return result;
}

} // namespace eon
