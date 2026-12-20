#pragma once

#include "engine/deuteros_amiga_earth_city_released_selector_eon.hpp"

#include <cassert>

// Run on copies at the actual release boundary, before the hit map advances.
inline void test_deuteros_amiga_earth_city_released_selector(
    const eon::DeuterosAmigaEarthCityInputGateEonResult& gate,
    const eon::DeuterosAmigaInputDeviceEonResult& input,
    const eon::DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t destination,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto private_hit = hit;
    auto detached = gate;
    detached.eon_applied = false;
    assert(!advance_deuteros_amiga_earth_city_released_selector(detached, input, std::nullopt,
        private_hit, profile, stage, destination, private_memory).accepted);
    assert(private_memory.checksum() == checksum && private_hit.last_sequence() == hit.last_sequence());
    const auto released = advance_deuteros_amiga_earth_city_released_selector(gate, input, std::nullopt,
        private_hit, profile, stage, destination, private_memory);
    if (!released.accepted) throw std::runtime_error("Deuteros Earth City released selector: " + released.error);
    const auto x = memory.read_linear_range(0x1ffc8, 2), y = memory.read_linear_range(0x1ffce, 2);
    assert(x && y && released.selection.sequence > hit.last_sequence()
        && released.selection.mouse_x == ((std::uint16_t{(*x)[0]} << 8U) | (*x)[1])
        && released.selection.mouse_y == ((std::uint16_t{(*y)[0]} << 8U) | (*y)[1]));
    const auto advanced_checksum = private_memory.checksum();
    assert(!advance_deuteros_amiga_earth_city_released_selector(gate, input, released,
        private_hit, profile, stage, destination, private_memory).accepted
        && private_memory.checksum() == advanced_checksum && memory.checksum() == checksum);
}

// Supply the actual subsequent left press before its pre-dispatch effects.
inline void test_deuteros_amiga_earth_city_released_click(
    const eon::DeuterosAmigaEarthCityReleasedSelectorEonResult& released,
    const eon::DeuterosAmigaInputDeviceEonHostEvent& event,
    const eon::DeuterosAmigaInputDeviceEonResult& input,
    const eon::DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t destination,
    const eon::DeuterosAmigaGraphicsEonCompatibilityService& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto private_hit = hit;
    auto private_graphics = graphics;
    auto detached = released;
    detached.accepted = false;
    assert(!advance_deuteros_amiga_earth_city_released_click(detached, event, input, private_hit,
        profile, stage, destination, private_memory, &private_graphics).accepted);
    auto stale = released;
    stale.host_event_count = input.checkpoint.host_event_count;
    assert(!advance_deuteros_amiga_earth_city_released_click(stale, event, input, private_hit,
        profile, stage, destination, private_memory, &private_graphics).accepted);
    assert(private_memory.checksum() == checksum && private_hit.last_sequence() == hit.last_sequence());
    const auto result = advance_deuteros_amiga_earth_city_released_click(released, event, input, private_hit,
        profile, stage, destination, private_memory, &private_graphics);
    if (!result.accepted) throw std::runtime_error("Deuteros Earth City released click: " + result.error);
    assert(result.button.stop_before_address == 0x22354 && result.button.eon_applied
        && result.dispatch.sequence == released.selection.sequence && result.dispatch.action_target == 0x20cfe
        && !result.dispatch.original_action_call_executed && memory.checksum() == checksum);
}

// Supply the actual pre-dispatch state after the later left press.
inline void test_deuteros_amiga_earth_city_reentry(
    const eon::DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    const eon::DeuterosAmigaEarthCityReleasedSelectorEonResult& released,
    const eon::DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const eon::DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = previous;
    detached.returned.eon_returned = false;
    assert(!advance_deuteros_amiga_earth_city_reentry(detached, released, button, released.selection,
        dispatch, profile, stage, private_memory).accepted && private_memory.checksum() == checksum);
    const auto entry = advance_deuteros_amiga_earth_city_reentry(previous, released, button,
        released.selection, dispatch, profile, stage, private_memory);
    if (!entry.accepted) throw std::runtime_error("Deuteros Earth City reentry: " + entry.error);
    assert(entry.checkpoint.eon_branch_only && !entry.checkpoint.merged_into_observed_guest_state
        && entry.checkpoint.selected_action_target == 0x20cfe && memory.checksum() == checksum);
}

inline void test_deuteros_amiga_earth_city_hover_reentry(
    const eon::DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    const eon::DeuterosAmigaEarthCityHoverEonResult& hover,
    const eon::DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const eon::DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto stale = hover;
    stale.host_event_count = button.host_event_count;
    assert(!advance_deuteros_amiga_earth_city_reentry(previous, stale, button, dispatch,
        profile, stage, private_memory).accepted && private_memory.checksum() == checksum);
    auto detached = hover;
    detached.accepted = false;
    assert(!advance_deuteros_amiga_earth_city_reentry(previous, detached, button, dispatch,
        profile, stage, private_memory).accepted && private_memory.checksum() == checksum);
    const auto entry = advance_deuteros_amiga_earth_city_reentry(previous, hover, button, dispatch,
        profile, stage, private_memory);
    if (!entry.accepted) throw std::runtime_error("Deuteros Earth City hover reentry: " + entry.error);
    assert(!hover.selection.selector_changed && entry.checkpoint.eon_branch_only
        && entry.checkpoint.selected_action_target == 0x20cfe && memory.checksum() == checksum);
}
