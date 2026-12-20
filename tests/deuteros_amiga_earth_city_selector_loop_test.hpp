#pragma once

#include "engine/deuteros_amiga_earth_city_selector_loop_eon.hpp"

#include <cassert>

// Run on private copies of a registered input device and the live staged
// title. The events pass through the real Eon input.device adapter.
inline void test_deuteros_amiga_earth_city_selector_loop(
    const eon::DeuterosAmigaEarthCityDispatchEonResult& entry,
    const eon::DeuterosAmigaInputDeviceEonCompatibilityService& input_device,
    const eon::DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit_service,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t stage_destination,
    std::span<const std::uint8_t> input_source_table, const eon::NativeRuntimeMemory& memory,
    const eon::DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    using namespace eon;
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    auto device = input_device;
    auto hit = hit_service;
    auto branch = memory;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> branch_graphics;
    if (graphics) branch_graphics = *graphics;
    const DeuterosAmigaInputDeviceEonHostEvent motion{Kind::mouse_motion, 0, 0, 0, 32, 72, false};
    const auto motion_input = device.submit_host_event(motion, input_source_table, branch);
    if (!motion_input.accepted) throw std::runtime_error("Deuteros Earth City motion: " + motion_input.error);
    const auto hover = advance_deuteros_amiga_earth_city_hover(
        entry, std::nullopt, motion, motion_input, hit, profile, stage, stage_destination, branch);
    if (!hover.accepted) throw std::runtime_error("Deuteros Earth City hover: " + hover.error);
    assert(hover.selection.mouse_x == 32 && hover.selection.mouse_y == 72
        && hover.selection.selector_index == 7);
    const auto before = branch.checksum();
    assert(!advance_deuteros_amiga_earth_city_hover(
        entry, hover, motion, motion_input, hit, profile, stage, stage_destination, branch).accepted);
    assert(branch.checksum() == before);
    const DeuterosAmigaInputDeviceEonHostEvent press{Kind::mouse_button_down, 0, 1, 0x4000, 32, 72, false};
    const auto press_input = device.submit_host_event(press, input_source_table, branch);
    if (!press_input.accepted) throw std::runtime_error("Deuteros Earth City press: " + press_input.error);
    const auto click = advance_deuteros_amiga_earth_city_click(
        hover, press, press_input, hit, profile, stage, stage_destination, branch,
        branch_graphics ? &*branch_graphics : nullptr);
    if (!click.accepted) throw std::runtime_error("Deuteros Earth City click: " + click.error);
    assert(click.button.stop_before_address == 0x22354 && click.dispatch.action_target == 0x20cfe
        && !click.dispatch.original_action_call_executed);
}
