#pragma once

#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include "engine/deuteros_amiga_turn_expiry_draw_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"

namespace eon {

// $23fa0 calls $23ca8 after the left button is released. The call
// can consume a pending turn before entering the $23fb0 press loop.
struct DeuterosAmigaReleasedTrainingCallEon {
    bool accepted = false;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::optional<std::uint32_t> held_scan_counter;
    DeuterosAmigaActionButtonEonCheckpoint button;
    DeuterosAmigaInputDeviceEonHostEvent event;
    DeuterosAmigaInputDeviceEonResult device;
};

[[nodiscard]] inline bool deuteros_released_training_call_valid(
    const DeuterosAmigaReleasedTrainingCallEon& call) {
    const auto& button = call.button;
    const auto& event = call.event;
    const auto& device = call.device;
    const auto previous_scan = button.initial_status_scan_counter;
    const auto next_scan = previous_scan
        ? std::optional<std::uint32_t>{(((*previous_scan + 1U) & 0xffU) ? ((*previous_scan + 1U) & 0xffU) : 1U)}
        : std::nullopt;
    const bool time_owned = button.initial_time_called || (next_scan && call.held_scan_counter == next_scan);
    return call.accepted && call.generation && call.host_event_count && call.stop_before_address == 0x23ca8
        && button.eon_applied && !button.original_execution_observed && time_owned
        && button.generation == call.generation && button.host_event_count < call.host_event_count
        && button.phase == DeuterosAmigaActionButtonPhase::waiting_release
        && button.stop_before_address == 0x23f96 && (button.input_word & 1U)
        && event.kind == DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up
        && event.mouse_button == 1 && !event.repeated && device.accepted
        && device.disposition == DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        && device.checkpoint.generation == call.generation
        && device.checkpoint.host_event_count == call.host_event_count
        && device.checkpoint.last_event_code == std::optional<std::uint16_t>{0xe8};
}

[[nodiscard]] inline DeuterosAmigaReleasedTrainingCallEon begin_deuteros_released_training_call(
    const DeuterosAmigaActionButtonEonCheckpoint& button, const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& device, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaReleasedTrainingCallEon out;
    out.accepted = true; out.generation = button.generation; out.host_event_count = device.checkpoint.host_event_count;
    out.stop_before_address = 0x23ca8; out.button = button; out.event = event; out.device = device;
    out.held_scan_counter = read(memory, 0x1bf30, 1);
    const auto input = read(memory, 0x1ffd4, 2);
    if (!deuteros_released_training_call_valid(out) || !input || (*input & 1U)
        || read(memory, 0x20291, 1) != 1 || read(memory, 0x202bc, 2) != 1
        || read(memory, 0x23f5e, 2) != button.saved_word
        || !code_owned(memory)
        || !matches(memory, 0x23fa0, 0x10, "8ab48bec94779d20eba2a86615b1b025c6741b735fe379bbae0fa511a7cca88d")
        || !matches(memory, 0x23ca8, 0x52, "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c"))
        out.accepted = false;
    return out;
}

[[nodiscard]] inline DeuterosAmigaActionButtonEonResult finish_deuteros_released_training_wait(
    const DeuterosAmigaReleasedTrainingCallEon& call, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionButtonEonResult result;
    const auto input = read(memory, 0x1ffd4, 2);
    if (!deuteros_released_training_call_valid(call) || !input || (*input & 1U)
        || read(memory, 0x20291, 1) != 0 || read(memory, 0x202bc, 2) != 1
        || read(memory, 0x1c396, 1) != 0 || read(memory, 0x23f5e, 2) != call.button.saved_word
        || !matches(memory, 0x23fa0, 0x10, "8ab48bec94779d20eba2a86615b1b025c6741b735fe379bbae0fa511a7cca88d")) {
        result.error = "Deuteros released turn lacks its owned press-loop return";
        return result;
    }
    result.checkpoint = call.button;
    result.checkpoint.host_event_count = call.host_event_count;
    result.checkpoint.input_word = static_cast<std::uint16_t>(*input);
    result.checkpoint.phase = DeuterosAmigaActionButtonPhase::waiting_press;
    result.checkpoint.stop_before_address = 0x23fb0;
    result.checkpoint.initial_time_called = true;
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosActiveTrainingQueueEon advance_deuteros_released_training_queue(
    const DeuterosAmigaReleasedTrainingCallEon& call, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!deuteros_released_training_call_valid(call)
        || !matches(memory, 0x23fa0, 0x10, "8ab48bec94779d20eba2a86615b1b025c6741b735fe379bbae0fa511a7cca88d"))
        return {};
    auto next = memory;
    auto queue = deuteros_active_training_detail::advance(call.generation, call.host_event_count, next, true);
    if (!queue.accepted)
        queue = deuteros_idle_first_training_detail::advance(call.generation, call.host_event_count, next, true);
    if (queue.accepted) memory = std::move(next);
    return queue;
}

// The expiry branch has the same released caller, but must first pass
// through the countdown and graphics services before the first queue.
[[nodiscard]] inline DeuterosAmigaResearchTurnDeliveryEon advance_deuteros_released_expiry_delivery(
    const DeuterosAmigaReleasedTrainingCallEon& call, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!deuteros_released_training_call_valid(call) || read(memory, 0x20291, 1) != 1
        || read(memory, 0x1c397, 1) != 1 || (read(memory, 0x1ffd4, 2).value_or(1) & 1U)
        || !matches(memory, 0x23ca8, 0x52, "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c"))
        return {};
    return deuteros_research_turn_delivery_detail::deliver(call.generation, call.host_event_count, memory);
}

[[nodiscard]] inline DeuterosActiveTrainingQueueEon advance_deuteros_released_expiry_training_queue(
    const DeuterosAmigaReleasedTrainingCallEon& call, const DeuterosTurnExpiryDrawEon& draw,
    const DeuterosAmigaGraphicsEonCheckpoint& display, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!deuteros_released_training_call_valid(call) || !draw.accepted || !draw.eon_copied
        || draw.original_execution_observed || draw.generation != call.generation
        || draw.pulse != call.host_event_count || draw.caller_event != call.host_event_count
        || draw.stop_before_address != 0x23cd6 || draw.copied_bytes != 192
        || display.generation != call.generation || read(memory, 0x1c397, 1) != 0
        || read(memory, 0x20291, 1) != 1) return {};
    auto next = memory;
    auto queue = deuteros_active_training_detail::advance(call.generation, call.host_event_count, next, true);
    if (!queue.accepted)
        queue = deuteros_idle_first_training_detail::advance(call.generation, call.host_event_count, next, true);
    if (queue.accepted) memory = std::move(next);
    return queue;
}
} // namespace eon
