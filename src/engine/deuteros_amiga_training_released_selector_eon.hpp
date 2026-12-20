#pragma once

#include "engine/deuteros_amiga_training_selector_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaTrainingReleasedSelectorEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

// $223f0 executes on release even when the pointer has not moved.
[[nodiscard]] inline DeuterosAmigaTrainingReleasedSelectorEonResult
advance_deuteros_amiga_training_released_selector(const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingEntryEonResult& entry, const DeuterosAmigaInputDeviceEonResult& event,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit, const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t destination, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingReleasedSelectorEonResult result;
    const auto word = read(memory, 0x1ffd4, 2);
    if (!entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !input.eon_applied || input.original_execution_observed || !input.selector_resumed
        || input.waiting_for_release || input.stop_before_address != 0x223f0
        || !input.generation || input.generation != entry.generation || hit.generation() != input.generation
        || input.host_event_count <= entry.host_event_count || !event.accepted
        || event.checkpoint.generation != input.generation || event.checkpoint.host_event_count != input.host_event_count
        || event.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || (event.checkpoint.last_event_code != std::optional<std::uint16_t>{0xe8}
            && event.checkpoint.last_event_code != std::optional<std::uint16_t>{0xe9})
        || !word || (*word & 3U) || *word != input.input_word
        || !matches(memory, 0x223f0, 0x370, DeuterosAmigaTitleHitSelectionEonCompatibilityService::selector_sha256)) {
        result.error = "Deuteros Training selector lacks its owned release or source"; return result;
    }
    auto next = memory;
    auto next_hit = hit;
    const auto selected = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0, profile, stage, destination, next);
    if (!selected.accepted || !selected.outcome) { result.error = selected.error; return result; }
    result.generation = input.generation; result.host_event_count = input.host_event_count;
    result.selection = *selected.outcome; result.accepted = true;
    memory = std::move(next); hit = std::move(next_hit);
    return result;
}

struct DeuterosAmigaTrainingReleasedClickEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
};

// The next actual left press consumes the release-selected slot.
[[nodiscard]] inline DeuterosAmigaTrainingReleasedClickEonResult
advance_deuteros_amiga_training_released_click(const DeuterosAmigaTrainingReleasedSelectorEonResult& released,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit, const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t destination, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    DeuterosAmigaTrainingReleasedClickEonResult result;
    const auto& selection = released.selection;
    const auto& prior = hit.last_selection_outcome();
    if (!released.accepted || !released.generation || released.generation != hit.generation()
        || !prior || *prior != selection || selection.selector_changed
        || !((selection.selector_identity == 10 && selection.selector_index == 15 && selection.dispatch_target == 0x242d0)
            || (selection.selector_identity == 4 && selection.selector_index == 7 && selection.dispatch_target == 0x20cfe))
        || !input.accepted || input.checkpoint.generation != released.generation
        || input.checkpoint.host_event_count <= released.host_event_count
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated
        || !deuteros_action_button_detail::matches(memory, 0x40574, 12,
            "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !deuteros_action_button_detail::matches(memory, 0x222c0, 12,
            "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")) {
        result.error = "Deuteros Training reentry lacks its owned release or click"; return result;
    }
    auto next = memory;
    auto next_hit = hit;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> next_graphics;
    if (graphics) next_graphics = *graphics;
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(released.generation, 0x222cc,
        input.checkpoint.host_event_count, next);
    if (!button.accepted || button.checkpoint.stop_before_address != 0x22354
        || button.checkpoint.pointer_x != selection.mouse_x || button.checkpoint.pointer_y != selection.mouse_y) {
        result.error = button.accepted ? "Deuteros Training reentry stopped at another button branch" : button.error;
        return result;
    }
    const auto dispatch = next_hit.advance_pre_dispatch(selection.sequence, selection, profile, stage, destination,
        next, next_graphics ? &*next_graphics : nullptr);
    if (!dispatch.accepted || !dispatch.outcome) { result.error = dispatch.error; return result; }
    result.button = button.checkpoint; result.dispatch = *dispatch.outcome; result.accepted = true;
    memory = std::move(next); hit = std::move(next_hit);
    if (graphics) *graphics = std::move(*next_graphics);
    return result;
}

// Re-enter an already selected Training callback without claiming a second
// hover-text draw. The release owns the new selection and the later press.
[[nodiscard]] inline DeuterosAmigaTrainingEntryEonResult
advance_deuteros_amiga_training_reentry(const DeuterosAmigaTrainingEntryEonResult& previous,
    const DeuterosAmigaTrainingReleasedSelectorEonResult& released,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingEntryEonResult result;
    const auto& selection = released.selection;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !released.accepted || !released.generation || released.generation != previous.generation
        || selection.selector_changed || selection.selector_identity != 10 || selection.selector_index != 15
        || selection.dispatch_target != 0x242d0 || selection.sequence <= previous.selection_sequence
        || !button.eon_applied || button.original_execution_observed || button.generation != released.generation
        || button.host_event_count <= released.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || dispatch.sequence != selection.sequence || dispatch.selector_identity != 10
        || dispatch.selector_index != 15 || dispatch.action_target != 0x242d0 || dispatch.mode_word != 1
        || dispatch.stop_before_address != 0x2238e || dispatch.original_action_call_executed
        || read(memory, 0x22292, 4) != 10 || read(memory, 0x2229e, 2) != 15
        || read(memory, 0x212ec, 4) != 0x242d0 || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x242d0, 0x2a, "db2b36e31b0d7a5f047a29ef3361a586de5c5efc2cedb9fd968d3279043daa2e")
        || !matches(memory, 0x2421a, 0x30, "fbd42696109ccb53ce316eb1525d2ea771042623c9d7cdac00cce84ae4486b07")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f9ac, 14, "6a01d2abb585f3bd99d565143c3ddf2d2c4939f955ae290944fa9b804f075112")) {
        result.error = "Deuteros Training reentry lacks its owned callback or descriptor"; return result;
    }
    const auto row = memory.read_linear_range(0x3f9ac, 14);
    if (!row || ((*row)[0] & 0x80U)) { result.error = "Deuteros Training descriptor is unsupported"; return result; }
    NativeRuntimeEffectBatch effects{"deuteros-training-reentry-" + std::to_string(released.generation)
        + "-" + std::to_string(button.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, MemoryTransferElementWidth::word, dispatch.flags_after | 3U);
    for (std::uint32_t i = 0; i < 14; ++i) {
        add(0x3f7deU + i, MemoryTransferElementWidth::byte, (*row)[i]);
        add(0x3f7ecU + i, MemoryTransferElementWidth::byte, (*row)[i]);
    }
    add(0x241e8, MemoryTransferElementWidth::byte, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = released.generation; result.selection_sequence = selection.sequence;
    result.host_event_count = button.host_event_count; result.stop_before_address = 0x24226;
    result.return_address = 0x242de; result.palette_index = 0;
    result.flags_after = static_cast<std::uint16_t>(dispatch.flags_after | 3U);
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
