#pragma once

#include "engine/deuteros_amiga_title_clock_status_eon.hpp"
#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchTurnDeliveryEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0, caller_event = 0;
    std::uint32_t stop_before_address = 0;
};

namespace deuteros_research_turn_delivery_detail {
// The caller must first establish the owned $23ca8 entry and pending flag.
[[nodiscard]] inline DeuterosAmigaResearchTurnDeliveryEon deliver(
    std::uint64_t generation, std::uint64_t event, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchTurnDeliveryEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto countdown = read(memory, 0x1c397, 1);
    if (!countdown) return reject("Deuteros turn delivery countdown is unowned");
    const bool expires = *countdown == 1;
    if (expires && !read(memory, 0x3940a, 2))
        return reject("Deuteros turn delivery countdown word is unowned");
    if (!expires && (read(memory, 0x19d5a, 2) != 0
        || !read(memory, 0x19d64, 2) || !read(memory, 0x2e432, 1)))
        return reject("Deuteros turn delivery requires an active resource service");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-turn-delivery-" + std::to_string(generation)
        + "-" + std::to_string(event), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x38cba, MemoryTransferElementWidth::word, 0);
    if (*countdown) add(0x1c397, MemoryTransferElementWidth::byte, *countdown - 1U);
    if (expires) add(0x3940a, MemoryTransferElementWidth::word, (*read(memory, 0x3940a, 2) - 1U) & 0xffffU);
    else {
        if (!matches(memory, 0x22e86, 0xa2, "b954eb6e919504d84f5fcb5595676404ed53f6d01fb9c3726779159f71b0e99d"))
            return reject("Deuteros turn delivery lacks its owned resource service");
        add(0x2e432, MemoryTransferElementWidth::byte, 0);
        add(0x19d5a, MemoryTransferElementWidth::word, 0);
        add(0x19d64, MemoryTransferElementWidth::word, 0);
    }
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = generation; result.pulse = event; result.caller_event = event;
    result.stop_before_address = expires ? 0x36498U : 0x23cdaU;
    result.accepted = true;
    memory = std::move(next);
    return result;
}
} // namespace deuteros_research_turn_delivery_detail

// A held action button repeats the $23ca8 service at $23f7e. Admit a
// newly requested clock rollover and the idle first simulation service.
// The remaining simulation services must each be accounted for separately.
[[nodiscard]] inline DeuterosAmigaResearchTurnDeliveryEon
advance_deuteros_amiga_research_turn_delivery(
    const DeuterosAmigaTitleClockStatusEonResult& clock,
    const DeuterosAmigaActionButtonEonCheckpoint& button, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchTurnDeliveryEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto input = read(memory, 0x1ffd4, 2);
    if (!clock.accepted || !clock.eon_applied || clock.original_execution_observed
        || clock.paused || !clock.period_wrapped || !clock.generation || !clock.pulse
        || !button.eon_applied || button.original_execution_observed
        || button.generation != clock.generation || !button.host_event_count
        || button.phase != DeuterosAmigaActionButtonPhase::waiting_release
        || button.stop_before_address != 0x23f96
        || read(memory, 0x20291, 1) != 1 || read(memory, 0x20278, 4) != clock.counter_after
        || !input || !(*input & 1U)
        || !matches(memory, 0x23f78, 0x28, "c4f4dc081104bc063885f6ea0f0fbf56797c460019d4e75aab011d89a4ee077b")
        || !matches(memory, 0x23ca8, 0x52, "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c"))
        return reject("Deuteros turn delivery lacks its owned rollover and held-button caller");

    auto delivered = deuteros_research_turn_delivery_detail::deliver(clock.generation, clock.pulse, memory);
    delivered.caller_event = button.host_event_count;
    return delivered;
}

} // namespace eon
