#pragma once

#include "engine/deuteros_amiga_training_held_repeat_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingAdjustmentReleaseEonResult {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0, redraw_pulse = 0;
    std::uint32_t stop_before_address = 0, return_site = 0;
};

// Both adjustment callbacks test bit 0 after the redraw. A real left release
// takes the immediate RTS to $22390; a held button belongs to the VBL repeat
// path instead. This receipt does not run the dispatcher or advance a timer.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentReleaseEonResult
advance_deuteros_amiga_training_adjustment_release(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTrainingAdjustmentRedrawEonResult& redraw,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& device, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingAdjustmentReleaseEonResult result;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    const auto input = read(memory, 0x1ffd4, 2);
    const auto resource = read(memory, 0x19d54, 4);
    const auto value = hit ? read(memory, 0x19d5aU + 2U * (hit->slot / 2U), 2) : std::nullopt;
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !selection.generation || !hit || hit->identity != selection.hit.identity
        || hit->index != selection.hit.index || hit->target != selection.hit.target
        || !button.eon_applied || button.original_execution_observed || button.generation != selection.generation
        || button.host_event_count <= selection.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || dispatch.sequence != button.host_event_count
        || dispatch.selector_identity != hit->identity || dispatch.selector_index != hit->index
        || dispatch.action_target != hit->target || dispatch.stop_before_address != 0x2238e
        || dispatch.original_action_call_executed || !redraw.accepted || !redraw.eon_rendered
        || redraw.original_execution_observed || redraw.generation != selection.generation
        || redraw.host_event_count != button.host_event_count || redraw.stop_before_address != 0x242ca
        || !device.accepted || device.checkpoint.generation != selection.generation
        || device.checkpoint.host_event_count <= redraw.host_event_count
        || device.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || device.checkpoint.last_event_code != std::optional<std::uint16_t>{0xe8}
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up
        || event.mouse_button != 1 || event.repeated || !input || (*input & 1U)
        || read(memory, 0x22292, 4) != hit->identity || read(memory, 0x2229e, 2) != hit->index
        || !resource || (*resource & 0xffffU) != redraw.values[0] || !value || *value != redraw.values[1U + hit->slot / 2U]
        || read(memory, 0x1f974, 4) != redraw.cursor_after
        || !matches(memory, 0x242ca, 6, "7850f5fc55d64e103e125d633c44fe4beaa1fa521b6fdd3108ad96092d2336ad")
        || !matches(memory, 0x24328, 0x16, "453c1955b7ec1a9f8af225f667b466458560110febd9829d1945f76dd070efe4")
        || !matches(memory, 0x24386, 0x16, "a07744636c60bc2a93a2dea20f6dfbe25c5c29aca23ec977f4685c1338447678")) {
        result.error = "Deuteros Training adjustment release lacks its owned redraw, caller or host release";
        return result;
    }
    result.generation = selection.generation;
    result.host_event_count = device.checkpoint.host_event_count;
    result.redraw_pulse = redraw.repeat_pulse;
    result.return_site = hit->target == 0x242fa ? 0x24334U : 0x24392U;
    result.stop_before_address = 0x22390;
    result.accepted = result.eon_applied = true;
    return result;
}

// The dispatcher and cache calculation are the same as for an unchanged
// adjustment, but the release event is the new input-wait identity.
struct DeuterosAmigaTrainingAdjustmentResumeEonResult {
    bool accepted = false, cache_updated = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t value = 0, detail = 0, stop_before_address = 0;
};

[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentResumeEonResult
advance_deuteros_amiga_training_adjustment_resume(
    const DeuterosAmigaTrainingAdjustmentReleaseEonResult& release,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingAdjustmentResumeEonResult result;
    if (!release.accepted || !release.eon_applied || release.original_execution_observed
        || !release.generation || release.generation != graphics.generation || !release.host_event_count
        || release.stop_before_address != 0x22390
        || (release.return_site != 0x24334 && release.return_site != 0x24392)) {
        result.error = "Training adjustment resume lacks its owned release"; return result;
    }
    if (read(memory, 0x222be, 1) != 0 || read(memory, 0x1be86, 1) != 1
        || read(memory, 0x22d34, 2) != 1 || read(memory, 0x222b2, 4) != 0x215b6
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")) {
        result.error = "Training adjustment resume lacks its owned dispatcher"; return result;
    }
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
    if (!value || !detail || !cached_value || !cached_detail) {
        result.error = "Training adjustment mode cache is unowned"; return result;
    }
    result.value = 0x80000000U | *value;
    result.detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    result.stop_before_address = 0x2239e;
    if (*cached_value != result.value || *cached_detail != result.detail) {
        const auto applied = memory.apply({"deuteros-training-adjustment-mode-" + std::to_string(release.generation)
            + "-" + std::to_string(release.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.detail}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.cache_updated = true; result.stop_before_address = 0x20ae2;
    }
    result.generation = release.generation; result.host_event_count = release.host_event_count;
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_training_adjustment_input(
    const DeuterosAmigaTrainingAdjustmentResumeEonResult& mode,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    const std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!mode.accepted || mode.cache_updated || mode.original_execution_observed || !mode.generation
        || mode.stop_before_address != 0x2239e || read(memory, 0x1be86, 1) != 1
        || read(memory, 0x1be88, 4) != mode.value || read(memory, 0x1be8c, 4) != mode.detail
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")) {
        DeuterosAmigaActionInputReturnEonResult result;
        result.error = "Training adjustment input lacks its owned mode return"; return result;
    }
    return deuteros_training_input_wait_detail::advance(mode.generation, mode.host_event_count,
        waiting, host_event_count, memory);
}

} // namespace eon
