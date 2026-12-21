#pragma once

#include "engine/deuteros_amiga_training_control_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingAdjustmentEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, resource_before = 0, resource_after = 0;
    std::uint16_t value_before = 0, value_after = 0;
    std::uint16_t field_index = 0;
    bool changed = false, eon_applied = false, original_execution_observed = false;
};

// Execute one iteration only. $242fa and $2433e both select D0=2 for
// these two controls. The redraw and held-button loop remain separate.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentEonResult
advance_deuteros_amiga_training_adjustment(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingAdjustmentEonResult result;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !selection.generation || !hit || hit->slot != selection.hit.slot
        || hit->identity != selection.hit.identity || hit->index != selection.hit.index
        || hit->target != selection.hit.target || !button.eon_applied || button.original_execution_observed
        || button.generation != selection.generation || button.host_event_count <= selection.host_event_count
        || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || !dispatch.sequence || dispatch.selector_identity != hit->identity || dispatch.selector_index != hit->index
        || dispatch.action_target != hit->target || dispatch.stop_before_address != 0x2238e
        || dispatch.original_action_call_executed || read(memory, 0x22292, 4) != hit->identity
        || read(memory, 0x2229e, 2) != hit->index
        || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !matches(memory, 0x242fa, 0xa2, "f91811227d8f7f7e2ece41e32a7f96710ca765e56d85d09b97bb81eb4fef04f9")
        || !matches(memory, 0x2423c, 0x5c, "a3d30b70af8fe18a1ca0aaad8ec7bd20e453ecce54ea8afb5868eb96e5898407")) {
        result.error = "Deuteros Training adjustment lacks its owned dispatch or source";
        return result;
    }
    const auto field = static_cast<std::uint16_t>(hit->slot / 2U);
    const auto resource = read(memory, 0x19d54, 4), value = read(memory, 0x19d5aU + 2U * field, 2);
    const auto gate = read(memory, 0x19d64U + 2U * field, 2), limit = read(memory, 0x241ceU + 2U * field, 2);
    if (!resource || !value || !gate || !limit) {
        result.error = "Deuteros Training adjustment values are unowned"; return result;
    }
    const bool subtract = hit->target == 0x242fa || hit->target == 0x242fe;
    const bool change = !*gate && (subtract ? *value != 0 : *resource != 0 && *value < 100 && *value < *limit);
    const auto next_value = static_cast<std::uint16_t>(change ? (subtract ? *value - 1U : *value + 1U) : *value);
    const auto next_resource = change ? (subtract ? *resource + 1U : *resource - 1U) : *resource;
    if (change) {
        const auto applied = memory.apply({"deuteros-training-adjustment-" + std::to_string(selection.generation)
            + "-" + std::to_string(button.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d5aU + 2U * field},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, next_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d54},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_resource}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.generation = selection.generation; result.host_event_count = button.host_event_count;
    result.resource_before = *resource; result.resource_after = next_resource;
    result.value_before = static_cast<std::uint16_t>(*value); result.value_after = next_value;
    result.field_index = field;
    result.changed = change;
    result.stop_before_address = change ? 0x2423cU : 0x22390U;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
