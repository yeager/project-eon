#pragma once

#include "engine/deuteros_amiga_training_adjustment_redraw_eon.hpp"
#include "engine/deuteros_amiga_title_vblank_counter_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingButtonVblankEonResult {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::uint64_t generation = 0, pulse = 0;
    std::uint16_t input_before = 0, input_after = 0, timer_before = 0, timer_after = 0;
    bool repeat_ready = false;
    std::string error;
};

// Project the $20478 button timer at a real host VBL pulse, after the
// registered title counter. The earlier interrupt services are not emulated
// by this projection. Mouse callbacks alone supply the button bits.
[[nodiscard]] inline DeuterosAmigaTrainingButtonVblankEonResult
advance_deuteros_amiga_training_button_vblank(std::uint64_t generation, std::uint64_t pulse,
    const DeuterosAmigaTitleVblankCounterEonResult& counter, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingButtonVblankEonResult result;
    const auto input = read(memory, 0x1ffd4, 2), timer = read(memory, 0x1ffd6, 2);
    if (!generation || !pulse || !counter.accepted || counter.after != counter.before + 4U
        || read(memory, 0x20284, 4) != counter.after || !input || !timer
        || (*input & ~7U) || *timer > 50U
        || !matches(memory, 0x202ca, 0x12, "924393348337ef05a54474d5756a8dc41b5693995886447d3853f2a80207c9fe")
        || !matches(memory, 0x202dc, 0x1ce, "d80cfcb179ec13e261cbeab7b83fdaf8bc806f4735044b9e7850b7b0179b8e96")
        || !matches(memory, 0x20478, 0x32, "1977e5d911448ced1e51a1e2f5928a6f66065a942e093acd7932248967cf78b8")
        || !matches(memory, 0x1f0d0, 0x20, "28651e28b68841c2d763d2b262a1977f94d8f170d270d96101d5b40d8fc96020")) {
        result.error = "Deuteros Training button VBL lacks its owned server, counter or input";
        return result;
    }
    result.input_before = static_cast<std::uint16_t>(*input);
    result.timer_before = static_cast<std::uint16_t>(*timer);
    result.input_after = result.input_before;
    if (!(*input & 1U)) result.timer_after = 25;
    else {
        // The source sets bit 2 only when the old timer is zero.
        if (!*timer) result.input_after = static_cast<std::uint16_t>(*input | 4U);
        result.timer_after = static_cast<std::uint16_t>(*timer ? *timer - 1U : 0U);
    }
    const auto applied = memory.apply({"deuteros-training-button-vblank-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, result.input_after},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, result.timer_after}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = generation; result.pulse = pulse;
    result.repeat_ready = (result.input_after & 5U) == 5U;
    result.accepted = result.eon_applied = true;
    return result;
}

struct DeuterosAmigaTrainingHeldRepeatEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t pulse = 0;
    DeuterosAmigaTrainingAdjustmentEonResult adjustment;
};

struct DeuterosAmigaTrainingHeldRepeatSession {
    DeuterosAmigaTrainingControlSelectionEonResult selection;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
};

// Resume the same held button after $242ca returns to $24328/$24386.
// No host event is created for a repeat. The VBL pulse identifies its effects.
[[nodiscard]] inline DeuterosAmigaTrainingHeldRepeatEonResult
advance_deuteros_amiga_training_held_repeat(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTrainingAdjustmentRedrawEonResult& redraw,
    const DeuterosAmigaTrainingButtonVblankEonResult& vblank, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingHeldRepeatEonResult result;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    const auto input = read(memory, 0x1ffd4, 2), timer = read(memory, 0x1ffd6, 2);
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !hit || hit->identity != selection.hit.identity || hit->index != selection.hit.index
        || hit->target != selection.hit.target || !button.eon_applied || button.original_execution_observed
        || !button.host_event_count || button.generation != selection.generation
        || button.host_event_count <= selection.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || !dispatch.sequence || dispatch.selector_identity != hit->identity || dispatch.selector_index != hit->index
        || dispatch.action_target != hit->target || dispatch.stop_before_address != 0x2238e
        || dispatch.original_action_call_executed || !redraw.accepted || !redraw.eon_rendered
        || redraw.original_execution_observed || redraw.stop_before_address != 0x242ca
        || redraw.generation != selection.generation || redraw.host_event_count != button.host_event_count
        || !vblank.accepted || !vblank.eon_applied || vblank.original_execution_observed
        || vblank.generation != selection.generation || !vblank.pulse
        || vblank.pulse <= redraw.repeat_pulse || !vblank.repeat_ready
        || !input || *input != vblank.input_after || !timer || *timer != vblank.timer_after
        || read(memory, 0x22292, 4) != hit->identity || read(memory, 0x2229e, 2) != hit->index
        || !matches(memory, 0x242ca, 6, "7850f5fc55d64e103e125d633c44fe4beaa1fa521b6fdd3108ad96092d2336ad")
        || !matches(memory, 0x24328, 0x16, "453c1955b7ec1a9f8af225f667b466458560110febd9829d1945f76dd070efe4")
        || !matches(memory, 0x24386, 0x16, "a07744636c60bc2a93a2dea20f6dfbe25c5c29aca23ec977f4685c1338447678")
        || !matches(memory, 0x242fa, 0xa2, "f91811227d8f7f7e2ece41e32a7f96710ca765e56d85d09b97bb81eb4fef04f9")
        || !matches(memory, 0x2423c, 0x5c, "a3d30b70af8fe18a1ca0aaad8ec7bd20e453ecce54ea8afb5868eb96e5898407")) {
        result.error = "Deuteros Training held repeat lacks its owned button, redraw, VBL or caller";
        return result;
    }
    const auto field = static_cast<std::uint16_t>(hit->slot / 2U);
    const auto resource = read(memory, 0x19d54, 4), value = read(memory, 0x19d5aU + 2U * field, 2);
    const auto gate = read(memory, 0x19d64U + 2U * field, 2), limit = read(memory, 0x241ceU + 2U * field, 2);
    if (!resource || !value || !gate || !limit || (*resource & 0xffffU) != redraw.values[0]
        || *value != redraw.values[1U + field]) {
        result.error = "Deuteros Training held repeat values differ from the redraw"; return result;
    }
    const bool subtract = hit->target == 0x242fa || hit->target == 0x242fe;
    const bool change = !*gate && (subtract ? *value != 0 : *resource != 0 && *value < 100 && *value < *limit);
    const auto next_value = static_cast<std::uint16_t>(change ? (subtract ? *value - 1U : *value + 1U) : *value);
    const auto next_resource = change ? (subtract ? *resource + 1U : *resource - 1U) : *resource;
    if (change) {
        const auto applied = memory.apply({"deuteros-training-held-repeat-" + std::to_string(selection.generation)
            + "-" + std::to_string(vblank.pulse), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d5aU + 2U * field},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, next_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d54},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_resource}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    auto& out = result.adjustment;
    out.generation = selection.generation; out.host_event_count = button.host_event_count;
    out.resource_before = *resource; out.resource_after = next_resource;
    out.value_before = static_cast<std::uint16_t>(*value); out.value_after = next_value;
    out.field_index = field;
    out.changed = change; out.stop_before_address = change ? 0x2423cU : 0x22390U;
    out.accepted = out.eon_applied = true;
    result.pulse = vblank.pulse; result.accepted = true;
    return result;
}

// Keep the initial click's host identity intact. A repeat redraw is scoped to
// its owned VBL pulse and cannot reuse the initial click's effect batch.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentRedrawEonResult
advance_deuteros_amiga_training_held_repeat_redraw(
    const DeuterosAmigaTrainingHeldRepeatEonResult& repeat,
    const DeuterosAmigaTrainingNumbersEonResult& numbers,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!repeat.accepted || !repeat.pulse || !repeat.adjustment.changed) {
        DeuterosAmigaTrainingAdjustmentRedrawEonResult result;
        result.error = "Deuteros Training repeat redraw lacks its owned changed pulse";
        return result;
    }
    return deuteros_training_redraw_detail::advance(
        repeat.adjustment, numbers, graphics, memory, repeat.pulse);
}

} // namespace eon
