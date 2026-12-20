#pragma once

#include "engine/deuteros_amiga_third_training_queue_eon.hpp"

namespace eon {

struct DeuterosTurnFractionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t carry_flags = 0, stop_before_address = 0;
};

// $230ce advances two byte fractions by $80. On carry, stop before
// processing the sixteen turn records. Without carry, $231de returns.
[[nodiscard]] inline DeuterosTurnFractionEon advance_deuteros_turn_fraction(
    const DeuterosThirdTrainingQueueEon& third, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnFractionEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto first = read(memory, 0x19d81, 1), second = read(memory, 0x19d83, 1);
    if (!third.accepted || third.original_execution_observed || !third.generation || !third.pulse
        || third.stop_before_address != 0x230ce || read(memory, 0x2e434, 1) != third.status
        || !first || !second
        || !matches(memory, 0x230ce, 0x112, "ba70f997fad8a00281f0efa8e551fb2728c2beb91eaecaaf7a48e87c2a7b8451"))
        return reject("Deuteros turn fractions lack their owned caller or source");
    const auto flags = (*first >= 128U ? 1U : 0U) | (*second >= 128U ? 2U : 0U);
    NativeRuntimeEffectBatch batch{"deuteros-turn-fraction-" + std::to_string(third.generation)
        + "-" + std::to_string(third.pulse), true, {}};
    const auto add = [&batch](std::uint32_t at, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value & 0xffU});
    };
    add(0x19d81, *first + 128U); add(0x19d83, *second + 128U);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = third.generation; result.pulse = third.pulse;
    result.carry_flags = flags; result.stop_before_address = flags ? 0x230f4U : 0x231e0U;
    result.accepted = true;
    return result;
}

} // namespace eon
