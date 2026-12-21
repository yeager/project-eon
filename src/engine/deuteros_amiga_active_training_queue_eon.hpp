#pragma once

#include "engine/deuteros_amiga_research_team_allocation_eon.hpp"
#include "engine/deuteros_amiga_research_turn_delivery_eon.hpp"
#include "engine/deuteros_amiga_time_button_initial_call_eon.hpp"

namespace eon {

struct DeuterosActiveTrainingQueueEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0, remaining = 0, status = 0, team = 0;
    DeuterosResearchTeamAllocationEon allocation;
};

// The active first Training queue replaces the idle $22e86 branch in turn
// delivery. Stop after its countdown store or after the Research team store.
// The remaining training queues and the rest of the turn are still pending.
namespace deuteros_active_training_detail {
[[nodiscard]] inline DeuterosActiveTrainingQueueEon advance(
    std::uint64_t generation, std::uint64_t pulse, NativeRuntimeMemory& memory, bool released_call = false) {
    using namespace deuteros_action_button_detail;
    DeuterosActiveTrainingQueueEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto input = read(memory, 0x1ffd4, 2), countdown = read(memory, 0x1c397, 1);
    const auto trainees = read(memory, 0x19d5a, 2), timer = read(memory, 0x19d64, 2);
    const auto team = read(memory, 0x19dfc, 2);
    if (!generation || !pulse || read(memory, 0x20291, 1) != 1 || !input
        || (released_call ? (*input & 1U) != 0 : (*input & 1U) == 0)
        || !countdown || *countdown == 1 || !trainees || !*trainees || !timer || !team || *team > 170
        || !matches(memory, 0x23f78, 0x28, "c4f4dc081104bc063885f6ea0f0fbf56797c460019d4e75aab011d89a4ee077b")
        || !matches(memory, 0x23ca8, 0x52, "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c")
        || !matches(memory, 0x22e86, 0xa2, "b954eb6e919504d84f5fcb5595676404ed53f6d01fb9c3726779159f71b0e99d")
        || !matches(memory, 0x22f20, 8, "fa5a4b34581914a4b46418ba8caa4f0da6e989b5bcd5eabe67f9471fb0450122"))
        return reject("Deuteros active Training queue lacks its owned turn, countdown or source");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-active-training-queue-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x38cba, Width::word, 0);
    if (*countdown) add(0x1c397, Width::byte, *countdown - 1U);
    const auto remaining = (*timer ? *timer : 24U) - 1U;
    const auto status = !remaining ? 3U : !*timer ? 1U : 2U;
    add(0x2e432, Width::byte, status);
    if (remaining) {
        add(0x19d5a, Width::word, *trainees);
        add(0x19d64, Width::word, remaining);
    }
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    if (!remaining && !*team) {
        result.allocation = advance_deuteros_research_team_allocation(generation, pulse, 0x22ec4, next);
        if (!result.allocation.accepted) return reject(result.allocation.error);
    }
    result.generation = generation; result.pulse = pulse;
    result.remaining = remaining; result.status = status;
    result.team = result.allocation.accepted ? result.allocation.team : *team;
    result.stop_before_address = remaining ? 0x22f28U : 0x22ecaU;
    result.accepted = true; memory = std::move(next);
    return result;
}
} // namespace deuteros_active_training_detail

[[nodiscard]] inline DeuterosActiveTrainingQueueEon
advance_deuteros_active_training_queue(const DeuterosAmigaTitleClockStatusEonResult& clock,
    const DeuterosAmigaActionButtonEonCheckpoint& button, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!clock.accepted || !clock.eon_applied || clock.original_execution_observed
        || clock.paused || !clock.period_wrapped || !clock.generation || !clock.pulse
        || !button.eon_applied || button.original_execution_observed
        || button.generation != clock.generation || !button.host_event_count
        || button.phase != DeuterosAmigaActionButtonPhase::waiting_release
        || button.stop_before_address != 0x23f96 || read(memory, 0x20278, 4) != clock.counter_after) {
        DeuterosActiveTrainingQueueEon result;
        result.error = "Deuteros active Training queue lacks its owned held caller";
        return result;
    }
    return deuteros_active_training_detail::advance(clock.generation, clock.pulse, memory);
}

[[nodiscard]] inline DeuterosActiveTrainingQueueEon
advance_deuteros_active_training_queue(const DeuterosAmigaTimeButtonInitialCallEon& call,
    NativeRuntimeMemory& memory) {
    if (!call.accepted || !call.eon_applied || call.original_execution_observed
        || call.stop_before_address != 0x23ca8
        || !deuteros_action_button_detail::matches(memory, 0x23ca8, 0x52,
            "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c")) {
        DeuterosActiveTrainingQueueEon result;
        result.error = "Deuteros active Training queue lacks its initial time caller";
        return result;
    }
    return deuteros_active_training_detail::advance(call.generation, call.host_event_count, memory);
}

} // namespace eon
