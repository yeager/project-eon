#pragma once

#include "engine/deuteros_amiga_earth_city_selector_resume_eon.hpp"
#include "engine/deuteros_amiga_earth_city_selector_loop_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_earth_city_entry_eon.hpp"
#include "engine/deuteros_amiga_earth_city_callback_return_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityReleasedSelectorEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

// $223f0 is called after release even when the pointer has not moved.
// Consume the real release once per host event and run the existing
// hash-bound hit map against the already owned pointer coordinates.
[[nodiscard]] inline DeuterosAmigaEarthCityReleasedSelectorEonResult
advance_deuteros_amiga_earth_city_released_selector(
    const DeuterosAmigaEarthCityInputGateEonResult& gate,
    const DeuterosAmigaInputDeviceEonResult& input,
    const std::optional<DeuterosAmigaEarthCityReleasedSelectorEonResult>& previous,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t stage_destination, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityReleasedSelectorEonResult result;
    const auto code = memory.read_linear_range(0x223f0, 0x370);
    if (!deuteros_earth_city_selector_detail::admitted(gate, memory)
        || hit.generation() != gate.generation || !input.accepted
        || input.checkpoint.generation != gate.generation || !input.checkpoint.host_event_count
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || (input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xe8}
            && input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xe9})
        || (previous && (!previous->accepted || previous->generation != gate.generation
            || input.checkpoint.host_event_count <= previous->host_event_count))
        || !code || to_hex(sha256(*code)) != DeuterosAmigaTitleHitSelectionEonCompatibilityService::selector_sha256) {
        result.error = "Deuteros Earth City selector lacks a later owned release or source";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    const auto selected = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0,
        profile, stage, stage_destination, next);
    if (!selected.accepted || !selected.outcome) {
        result.error = selected.error;
        return result;
    }
    result.generation = gate.generation;
    result.host_event_count = input.checkpoint.host_event_count;
    result.selection = *selected.outcome;
    result.accepted = true;
    memory = std::move(next);
    hit = std::move(next_hit);
    return result;
}

struct DeuterosAmigaEarthCityReleasedClickEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
};

// A stationary click uses the selector produced on release. The source
// $222c0 branch is evaluated again with the new live button word.
[[nodiscard]] inline DeuterosAmigaEarthCityReleasedClickEonResult
advance_deuteros_amiga_earth_city_released_click(
    const DeuterosAmigaEarthCityReleasedSelectorEonResult& released,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t stage_destination, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    DeuterosAmigaEarthCityReleasedClickEonResult result;
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition = DeuterosAmigaInputDeviceEonHostEventDisposition;
    const auto caller = memory.read_linear_range(0x40574, 12);
    const auto gate = memory.read_linear_range(0x222c0, 12);
    const auto& prior = hit.last_selection_outcome();
    const auto& selection = released.selection;
    if (!released.accepted || !released.generation || released.generation != hit.generation()
        || !prior || *prior != selection
        || (selection.selector_changed && !(selection.selector_identity == 0xf4
            && selection.selector_index == 0x56 && selection.dispatch_target == 0x332f4))
        || !((selection.selector_identity == 4 && selection.selector_index == 7
                && selection.dispatch_target == 0x20cfe)
            || (selection.selector_identity == 13 && selection.selector_index == 9
                && selection.dispatch_target == 0x25128)
            || (selection.selector_identity == 18 && selection.selector_index == 17
                && selection.dispatch_target == 0x3249e)
            || (selection.selector_identity == 0xf4 && selection.selector_index == 0x56
                && selection.dispatch_target == 0x332f4))
        || !input.accepted || input.checkpoint.generation != released.generation
        || input.checkpoint.host_event_count <= released.host_event_count
        || input.disposition != Disposition::wrote_rawmouse_state
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || event.kind != Kind::mouse_button_down || event.mouse_button != 1 || event.repeated
        || !caller || to_hex(sha256(*caller)) != "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49"
        || !gate || to_hex(sha256(*gate)) != "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9") {
        result.error = "Deuteros Earth City click lacks its owned released selector or left press";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> next_graphics;
    if (graphics) next_graphics = *graphics;
    if (selection.selector_changed) {
        if (!next_graphics) {
            result.error = "Deuteros Earth City released shuttle lacks owned graphics";
            return result;
        }
        // The release changed the selector. Complete its $22484 highlight
        // before consuming the following press.
        const NativeRuntimeEffectScope scope("deuteros-earth-released-shuttle-highlight-"
            + std::to_string(released.generation) + "-" + std::to_string(input.checkpoint.host_event_count));
        const auto highlight = deuteros_hover_highlight_detail::advance(
            {released.generation, 0x223f0, true}, selection, next_graphics->checkpoint(), next);
        if (!highlight.accepted) { result.error = highlight.error; return result; }
    }
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(
        released.generation, 0x222cc, input.checkpoint.host_event_count, next);
    if (!button.accepted || button.checkpoint.stop_before_address != 0x22354
        || button.checkpoint.pointer_x != selection.mouse_x || button.checkpoint.pointer_y != selection.mouse_y) {
        result.error = button.accepted ? "Deuteros Earth City click stopped at another input branch" : button.error;
        return result;
    }
    const auto dispatch = next_hit.advance_pre_dispatch(selection.sequence, selection,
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

// An unchanged Earth City selector does not redraw its hover label.
// Admit the next click through its earlier owned callback and the fresh
// release selection instead of pretending that the label was redrawn.
namespace deuteros_earth_city_reentry_detail {
[[nodiscard]] inline DeuterosAmigaEarthCityEntryEonResult
advance(
    const DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    std::uint64_t generation, std::uint64_t selector_event_count,
    const DeuterosAmigaTitleHitSelectionOutcome& owned_selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaEarthCityEntryEonResult result;
    if (!previous.accepted || !previous.returned.eon_returned || previous.returned.original_execution_observed
        || !generation || !selector_event_count || previous.returned.generation != generation
        || owned_selection != selection || selection.selector_changed
        || selection.selector_identity != 4 || selection.previous_selector_identity != 4
        || selection.selector_index != 7 || selection.dispatch_target != 0x20cfe
        || selection.branch != DeuterosAmigaTitleHitMapBranch::upper
        || !button.eon_applied || button.original_execution_observed || button.generation != generation
        || button.host_event_count <= selector_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || dispatch.sequence != selection.sequence || dispatch.action_target != 0x20cfe
        || read(memory, 0x1ffd4, 2) != button.input_word || read(memory, 0x22292, 4) != 4
        || read(memory, 0x2229e, 2) != 7 || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !matches(memory, 0x1c7e2, 10, "105f770919190e9f86db5ba67fd30d16b50ca172ad0afda77baaa303aa9ba9f1")
        || stage.size() != 0x6ca00) {
        result.error = "Deuteros Earth City reentry lacks its owned callback, release or click";
        return result;
    }
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::size_t>, 2>{{
            {0x22354, 60}, {0x212b0, 64}}}) {
        const auto live = memory.read_linear_range(address, size);
        const auto offset = static_cast<std::size_t>(address - 0x13000U);
        if (!live || !std::equal(live->begin(), live->end(), stage.begin() + static_cast<std::ptrdiff_t>(offset))) {
            result.error = "Deuteros Earth City reentry caller differs from its source";
            return result;
        }
    }
    try {
        DeuterosAmigaTitleInitializerEonCompatibilityService initializer(
            generation, selection, dispatch, profile, stage, memory);
        auto next = memory;
        const NativeRuntimeEffectScope scope("deuteros-earth-city-reentry-"
            + std::to_string(generation) + "-" + std::to_string(button.host_event_count));
        const auto applied = next.apply(initializer.effects());
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.checkpoint = initializer.checkpoint();
        memory = std::move(next);
        result.accepted = true;
    } catch (const std::exception& error) { result.error = error.what(); }
    return result;
}
} // namespace deuteros_earth_city_reentry_detail

[[nodiscard]] inline DeuterosAmigaEarthCityEntryEonResult
advance_deuteros_amiga_earth_city_reentry(
    const DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    const DeuterosAmigaEarthCityReleasedSelectorEonResult& released,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory) {
    if (!released.accepted) return {false, "Deuteros Earth City reentry lacks its released selector", {}};
    return deuteros_earth_city_reentry_detail::advance(previous, released.generation, released.host_event_count,
        released.selection, button, selection, dispatch, profile, stage, memory);
}

// Motion within the same hit slot does not redraw its label. A later
// unchanged hover is an owned selector result in its own right.
[[nodiscard]] inline DeuterosAmigaEarthCityEntryEonResult
advance_deuteros_amiga_earth_city_reentry(
    const DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    const DeuterosAmigaEarthCityHoverEonResult& hover,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory) {
    if (!hover.accepted) return {false, "Deuteros Earth City reentry lacks its owned hover", {}};
    return deuteros_earth_city_reentry_detail::advance(previous, hover.generation, hover.host_event_count,
        hover.selection, button, hover.selection, dispatch, profile, stage, memory);
}

} // namespace eon
