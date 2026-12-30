#pragma once

#include "engine/deuteros_amiga_automatic_research_pending_shared_return_eon.hpp"
#include "engine/deuteros_amiga_active_training_queue_eon.hpp"
#include "engine/deuteros_amiga_released_training_call_eon.hpp"

namespace eon {

// The first Training queue is the actual $23ca8 call in these paths.
// Retain the originating clock or initial button call without re-running
// the idle delivery service, which would clear the queue.
struct DeuterosAmigaResearchTrainingCallerEon {
    bool accepted = false;
    std::uint64_t generation = 0, pulse = 0, caller_event = 0;
    DeuterosActiveTrainingQueueEon queue;
    std::optional<DeuterosAmigaTitleClockStatusEonResult> clock;
    std::optional<DeuterosAmigaActionButtonEonCheckpoint> button;
    std::optional<DeuterosAmigaTimeButtonInitialCallEon> initial;
    std::optional<DeuterosAmigaReleasedTrainingCallEon> released;
    std::optional<DeuterosAmigaResearchTurnDeliveryEon> delivery;
};

[[nodiscard]] inline bool deuteros_research_training_caller_valid(
    const DeuterosAmigaResearchTrainingCallerEon& caller) {
    const auto& queue = caller.queue;
    if (caller.delivery) {
        const auto& d = *caller.delivery;
        return caller.accepted && !caller.initial && !caller.clock && !caller.button && !caller.released
            && !queue.accepted && d.accepted && !d.original_execution_observed
            && d.stop_before_address == 0x23cda && caller.generation && caller.pulse && caller.caller_event
            && d.generation == caller.generation && d.pulse == caller.pulse && d.caller_event == caller.caller_event;
    }
    if (!caller.accepted || !caller.generation || !caller.pulse || !caller.caller_event
        || !queue.accepted || queue.original_execution_observed
        || queue.generation != caller.generation || queue.pulse != caller.pulse
        || (queue.stop_before_address != 0x22f28 && queue.stop_before_address != 0x22eca))
        return false;
    if (caller.released) {
        const auto& released = *caller.released;
        return !caller.delivery && !caller.initial && !caller.clock && !caller.button && deuteros_released_training_call_valid(released)
            && released.generation == caller.generation && released.host_event_count == caller.caller_event
            && caller.pulse == released.host_event_count;
    }
    if (caller.initial) {
        const auto& initial = *caller.initial;
        return !caller.delivery && !caller.clock && !caller.button && initial.accepted && initial.eon_applied
            && !initial.original_execution_observed && initial.stop_before_address == 0x23ca8
            && initial.generation == caller.generation && initial.host_event_count == caller.caller_event
            && caller.pulse == initial.host_event_count;
    }
    if (caller.delivery) return false;
    if (!caller.clock || !caller.button) return false;
    const auto& clock = *caller.clock;
    const auto& button = *caller.button;
    return clock.accepted && clock.eon_applied && !clock.original_execution_observed
        && !clock.paused && clock.period_wrapped && clock.generation == caller.generation
        && clock.pulse == caller.pulse && button.eon_applied && !button.original_execution_observed
        && button.generation == caller.generation && button.host_event_count == caller.caller_event
        && button.phase == DeuterosAmigaActionButtonPhase::waiting_release
        && button.stop_before_address == 0x23f96 && (button.input_word & 1U);
}

// Idle first Training has already returned inside non-expiring delivery.
// Keep its caller identity without constructing an active Training receipt.
[[nodiscard]] inline DeuterosAmigaResearchTrainingCallerEon make_deuteros_research_training_caller(
    const DeuterosAmigaResearchTurnDeliveryEon& delivery) {
    DeuterosAmigaResearchTrainingCallerEon out;
    out.accepted = true; out.generation = delivery.generation; out.pulse = delivery.pulse;
    out.caller_event = delivery.caller_event; out.delivery = delivery;
    if (!deuteros_research_training_caller_valid(out)) out.accepted = false;
    return out;
}

[[nodiscard]] inline DeuterosAmigaResearchTrainingCallerEon make_deuteros_research_training_caller(
    const DeuterosActiveTrainingQueueEon& queue, const DeuterosAmigaTitleClockStatusEonResult& clock,
    const DeuterosAmigaActionButtonEonCheckpoint& button) {
    DeuterosAmigaResearchTrainingCallerEon out;
    out.accepted = true; out.generation = clock.generation; out.pulse = clock.pulse;
    out.caller_event = button.host_event_count; out.queue = queue; out.clock = clock; out.button = button;
    if (!deuteros_research_training_caller_valid(out)) out.accepted = false;
    return out;
}

[[nodiscard]] inline DeuterosAmigaResearchTrainingCallerEon make_deuteros_research_training_caller(
    const DeuterosActiveTrainingQueueEon& queue, const DeuterosAmigaTimeButtonInitialCallEon& initial) {
    DeuterosAmigaResearchTrainingCallerEon out;
    out.accepted = true; out.generation = initial.generation; out.pulse = initial.host_event_count;
    out.caller_event = initial.host_event_count; out.queue = queue; out.initial = initial;
    if (!deuteros_research_training_caller_valid(out)) out.accepted = false;
    return out;
}

[[nodiscard]] inline DeuterosAmigaResearchTrainingCallerEon make_deuteros_research_training_caller(
    const DeuterosActiveTrainingQueueEon& queue, const DeuterosAmigaReleasedTrainingCallEon& released) {
    DeuterosAmigaResearchTrainingCallerEon out;
    out.accepted = true; out.generation = released.generation; out.pulse = released.host_event_count;
    out.caller_event = released.host_event_count; out.queue = queue; out.released = released;
    if (!deuteros_research_training_caller_valid(out)) out.accepted = false;
    return out;
}

[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance_deuteros_amiga_automatic_research_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    const DeuterosAmigaResearchTrainingCallerEon& caller,
    const DeuterosAmigaGraphicsEonCheckpoint& display, NativeRuntimeMemory& memory) {
    DeuterosAmigaAutomaticResearchSharedReturnEon rejected;
    if (!deuteros_research_training_caller_valid(caller)) {
        rejected.error = "Automatic Research return lacks its owned Training caller";
        return rejected;
    }
    auto shared = deuteros_automatic_research_shared_detail::advance_deuteros_amiga_automatic_research_shared_return(
        returned, caller.generation, caller.pulse, caller.caller_event, display, memory);
    // This invocation already returned to $23fa6. The next local
    // instruction reaches the press loop at $23fb0.
    if (shared.accepted && caller.released && shared.stop_before_address == 0x23fa0)
        shared.stop_before_address = 0x23fb0;
    return shared;
}

[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance_deuteros_amiga_automatic_research_training_pending_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    const DeuterosAmigaResearchTrainingCallerEon& caller,
    const DeuterosAmigaGraphicsEonCheckpoint& display, NativeRuntimeMemory& memory) {
    DeuterosAmigaAutomaticResearchSharedReturnEon rejected;
    if (!deuteros_research_training_caller_valid(caller)) {
        rejected.error = "Pending automatic Research return lacks its owned Training caller";
        return rejected;
    }
    return deuteros_automatic_research_pending_detail::advance(returned, caller, display, memory);
}
} // namespace eon
