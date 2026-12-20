#pragma once

#include "engine/deuteros_amiga_earth_city_dispatch_eon.hpp"
#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaEarthCityHoverEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

struct DeuterosAmigaEarthCityClickEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
};

// Motion is an explicit Eon host mapping. The input.device result must
// already have admitted this event. Keep the hit service and memory atomic.
[[nodiscard]] inline DeuterosAmigaEarthCityHoverEonResult
advance_deuteros_amiga_earth_city_hover(
    const DeuterosAmigaEarthCityDispatchEonResult& entry,
    const std::optional<DeuterosAmigaEarthCityHoverEonResult>& previous,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t stage_destination, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityHoverEonResult result;
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition = DeuterosAmigaInputDeviceEonHostEventDisposition;
    const auto count = input.checkpoint.host_event_count;
    const auto input_word = memory.read_linear_range(0x1ffd4, 2);
    if (!entry.accepted || !entry.selector_ready || entry.stop_before_address != 0x223f0
        || !entry.generation || entry.generation != hit.generation()
        || input.checkpoint.generation != entry.generation || !input.accepted
        || (input.disposition != Disposition::wrote_rawmouse_state
            && input.disposition != Disposition::stopped_before_unknown_service
            && input.disposition != Disposition::callback_returned_without_queue)
        || event.kind != Kind::mouse_motion
        || event.repeated || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || event.mouse_x >= 320 || event.mouse_y >= 200 || !input_word || ((*input_word)[1] & 3U)
        || count <= entry.host_event_count
        || (previous && (!previous->accepted || previous->generation != entry.generation
            || count <= previous->host_event_count
            || previous->selection.sequence != hit.last_sequence()))) {
        result.error = "Deuteros Earth City hover lacks a later owned motion event";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    const auto mapped = next.apply({"deuteros-earth-city-motion-" + std::to_string(entry.generation)
        + "-" + std::to_string(count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, event.mouse_x},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, event.mouse_y}}});
    if (!mapped.accepted) { result.error = mapped.error; return result; }
    const auto selection = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0,
        profile, stage, stage_destination, next);
    if (!selection.accepted || !selection.outcome) {
        result.error = selection.error;
        return result;
    }
    result.generation = entry.generation;
    result.host_event_count = count;
    result.selection = *selection.outcome;
    memory = std::move(next);
    hit = std::move(next_hit);
    result.accepted = true;
    return result;
}

// A later left press consumes the last matching hover. The action target
// remains pending for its own source-bound handler.
[[nodiscard]] inline DeuterosAmigaEarthCityClickEonResult
advance_deuteros_amiga_earth_city_click(
    const DeuterosAmigaEarthCityHoverEonResult& hover,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t stage_destination,
    NativeRuntimeMemory& memory, DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    DeuterosAmigaEarthCityClickEonResult result;
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition = DeuterosAmigaInputDeviceEonHostEventDisposition;
    const auto& prior = hit.last_selection_outcome();
    if (!hover.accepted || !hover.generation || hit.generation() != hover.generation
        || !input.accepted || input.checkpoint.generation != hover.generation
        || input.checkpoint.host_event_count <= hover.host_event_count
        || input.disposition != Disposition::wrote_rawmouse_state || event.repeated
        || event.kind != Kind::mouse_button_down || event.mouse_button != 1
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || !prior || *prior != hover.selection || !hover.selection.selector_identity) {
        result.error = "Deuteros Earth City click lacks a later left press and matching hover";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> next_graphics;
    if (graphics) next_graphics = *graphics;
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(
        hover.generation, 0x222cc, input.checkpoint.host_event_count, next);
    if (!button.accepted || button.checkpoint.stop_before_address != 0x22354
        || button.checkpoint.pointer_x != hover.selection.mouse_x
        || button.checkpoint.pointer_y != hover.selection.mouse_y) {
        result.error = button.accepted ? "Deuteros Earth City click stopped at another input branch" : button.error;
        return result;
    }
    const auto dispatch = next_hit.advance_pre_dispatch(hover.selection.sequence, hover.selection,
        profile, stage, stage_destination, next, next_graphics ? &*next_graphics : nullptr);
    if (!dispatch.accepted || !dispatch.outcome) { result.error = dispatch.error; return result; }
    result.button = button.checkpoint;
    result.dispatch = *dispatch.outcome;
    memory = std::move(next);
    hit = std::move(next_hit);
    if (graphics) *graphics = std::move(*next_graphics);
    result.accepted = true;
    return result;
}

} // namespace eon
