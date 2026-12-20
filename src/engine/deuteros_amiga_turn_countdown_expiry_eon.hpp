#pragma once

#include "engine/deuteros_amiga_research_turn_delivery_eon.hpp"

namespace eon {

struct DeuterosTurnCountdownExpiryEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0, caller_event = 0;
    std::uint32_t stop_before_address = 0, draw_value = 0, draw_detail = 0;
};

// $23cd0 calls $36498 when the countdown expires. The clear tail-jumps
// to $23ef8, which resets the input gate before the graphics call.
[[nodiscard]] inline DeuterosTurnCountdownExpiryEon advance_deuteros_turn_countdown_expiry(
    const DeuterosAmigaResearchTurnDeliveryEon& delivery, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnCountdownExpiryEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!delivery.accepted || delivery.original_execution_observed || !delivery.generation
        || !delivery.pulse || !delivery.caller_event || delivery.stop_before_address != 0x36498
        || read(memory, 0x1c397, 1) != 0 || read(memory, 0x38cba, 2) != 0
        || !read(memory, 0x3940a, 2) || !read(memory, 0x1c396, 1)
        || !memory.read_linear_range(0x1c13c, 40)
        || !matches(memory, 0x23cca, 0x10, "ea3b92bd0cc8874de805c0cd3ffc73c6f98348e2d37c61c2d31e357978a7d22a")
        || !matches(memory, 0x36498, 0x16, "7f08a5e81e70250b3e1b8ce1d835338d059d657d7a78e6740ade41651c5c83c7")
        || !matches(memory, 0x23ef8, 0x12, "fee9db81d9189d8a7fd3acf73378a936a0614e9b6a66bd3bfec9e7c48e8d84fa"))
        return reject("Deuteros turn countdown expiry lacks its owned caller or source");
    NativeRuntimeEffectBatch effects{"deuteros-turn-countdown-expiry-" + std::to_string(delivery.generation)
        + "-" + std::to_string(delivery.pulse), true, {}};
    using Width = MemoryTransferElementWidth;
    for (std::uint32_t i = 0; i < 10; ++i)
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c13cU + i * 4U},
            Width::longword, NativeRuntimeByteOrder::big_endian, 0});
    effects.effects.push_back({effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c396},
        Width::byte, NativeRuntimeByteOrder::big_endian, 0});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = delivery.generation; result.pulse = delivery.pulse;
    result.caller_event = delivery.caller_event; result.draw_value = 0; result.draw_detail = 8;
    result.stop_before_address = 0x3fbf8; result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
