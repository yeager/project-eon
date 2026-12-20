#pragma once

#include "engine/deuteros_amiga_third_training_expiry_eon.hpp"

namespace eon {

struct DeuterosThirdTrainingQueueEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t remaining = 0, status = 0, stop_before_address = 0;
};

// $22fc0 advances the third queue before the next simulation service.
[[nodiscard]] inline DeuterosThirdTrainingQueueEon advance_deuteros_third_training_queue(
    const DeuterosSecondTrainingQueueEon& second, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosThirdTrainingQueueEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto count = read(memory, 0x19d5e, 2), timer = read(memory, 0x19d68, 2);
    if (!second.accepted || second.original_execution_observed || !second.generation || !second.pulse
        || second.stop_before_address != 0x22fc0 || read(memory, 0x2e433, 1) != second.status
        || !count || !timer || !read(memory, 0x2e434, 1)
        || !matches(memory, 0x22fc0, 0x10e, "83d739a350ce388615e0b407a643dd723723d6a8d32be58baab2fade4ad841fa"))
        return reject("Deuteros third Training queue lacks its owned caller or source");
    if (*count && *timer == 1) {
        const auto expiry = deuteros_third_training_detail::distribute(second.generation, second.pulse, memory);
        if (!expiry.accepted) return reject(expiry.error);
        result.generation = second.generation; result.pulse = second.pulse;
        result.remaining = expiry.remaining; result.status = expiry.status;
        result.stop_before_address = 0x230ce; result.accepted = true;
        return result;
    }
    const auto status = *count ? (*timer ? 2U : 1U) : 0U;
    const auto next_timer = *count ? (*timer ? *timer : 24U) - 1U : 0U;
    NativeRuntimeEffectBatch batch{"deuteros-third-training-queue-" + std::to_string(second.generation)
        + "-" + std::to_string(second.pulse), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x2e434, Width::byte, status);
    add(0x19d5e, Width::word, *count);
    add(0x19d68, Width::word, next_timer);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = second.generation; result.pulse = second.pulse;
    result.remaining = *count; result.status = status;
    result.stop_before_address = 0x230ce; result.accepted = true;
    return result;
}

} // namespace eon
