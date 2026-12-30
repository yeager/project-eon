#pragma once

#include "engine/deuteros_amiga_active_training_resume_eon.hpp"

namespace eon {

struct DeuterosSecondTrainingQueueEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t team = 0, remaining = 0, status = 0, stop_before_address = 0;
};

namespace deuteros_second_training_detail {
// $22f28 advances the queue and status pointers. The second queue uses
// Production's team slot and a capacity of 200 rather than 250.
[[nodiscard]] inline DeuterosSecondTrainingQueueEon advance(std::uint64_t generation,
    std::uint64_t pulse, std::uint32_t stop, std::uint32_t first_status, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosSecondTrainingQueueEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto count = read(memory, 0x19d5c, 2), timer = read(memory, 0x19d66, 2);
    const auto current_team = read(memory, 0x19dc6, 2);
    if (!generation || !pulse || stop != 0x22f28 || read(memory, 0x2e432, 1) != first_status
        || !count || !timer || !current_team || *current_team > 170
        || !matches(memory, 0x22f28, 0x9c, "33281c6d5f94b185528d8fe29c81e6035a17689a80016656d90f80723cbbe793")
        || !matches(memory, 0x22d86, 0x50, "531dfde360c4cc0e7871f5c8ca2cad2ad9f0e61d15f7d08a3846da8d77436b5c")
        || !matches(memory, 0x22dd6, 0x18, "eb0fffa3773b9e43de38565055f761c493d6b8ff4cfedc3bcd333a4505680006")
        || !matches(memory, 0x22e26, 0x60, "8e6f67fadef256013b914a083fe3bf41d0bfc4f54dff0b4adb37688aa5a030d8")
        || !matches(memory, 0x22dee, 16, "aa0a08c180d834553ce9182861e8a26b98e57c60c8d7be7e4832f0b63911f4b8"))
        return reject("Deuteros second Training queue lacks its owned caller or source");
    auto next = memory;
    auto team = *current_team;
    std::uint32_t remaining = *count, next_timer = *timer, status = 0;
    NativeRuntimeEffectBatch batch{"deuteros-second-training-queue-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (*count) {
        status = *timer ? 2U : 1U;
        next_timer = (*timer ? *timer : 24U) - 1U;
        if (!next_timer) {
            status = 3;
            if (!team) {
                const auto bitmap = next.read_linear_range(0x137f7, 22);
                if (!bitmap) return reject("Deuteros Training allocation bitmap is unowned");
                std::uint32_t byte = 0, mask = 0;
                for (std::uint32_t i = 0; i < bitmap->size() && !team; ++i)
                    for (std::uint32_t bit = 0; bit < 8; ++bit) {
                        const auto flag = 0x80U >> bit;
                        if (!((*bitmap)[i] & flag)) { team = 1U + i * 8U + bit; byte = i; mask = flag; break; }
                    }
                if (!team || team > 170 || !next.read_linear_range(0x197c2U + (team - 1U) * 8U, 8))
                    return reject("Deuteros Training allocation has no supported free slot");
                NativeRuntimeEffectBatch allocation{"deuteros-second-training-allocation-" + std::to_string(generation)
                    + "-" + std::to_string(pulse), true, {}};
                const auto reserve = [&allocation](std::uint32_t at, Width width, std::uint32_t value) {
                    allocation.effects.push_back({allocation.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                        NativeRuntimeByteOrder::big_endian, value});
                };
                reserve(0x137f7U + byte, Width::byte, (*bitmap)[byte] | mask);
                for (std::uint32_t i = 0; i < 8; ++i) reserve(0x197c2U + (team - 1U) * 8U + i, Width::byte, 0);
                reserve(0x19dc6, Width::word, team);
                const auto allocated = next.apply(allocation);
                if (!allocated.accepted) return reject(allocated.error);
            }
            const auto address = 0x197c2U + (team - 1U) * 8U;
            const auto record = next.read_linear_range(address, 8);
            if (!record) return reject("Deuteros Training team record is unowned");
            const bool new_name = !(*record)[1];
            if (new_name) {
                const auto counter = read(next, 0x1380e, 2), category = read(next, 0x22df2, 1);
                if (!counter || *counter >= 170 || !category)
                    return reject("Deuteros Training team name or category is unsupported");
                const auto name = *counter + 1U >= 170U ? 1U : *counter + 1U;
                add(0x1380e, Width::word, name); add(address + 1U, Width::byte, name);
                add(address + 6U, Width::word, 0); add(address + 3U, Width::byte, *category);
                add(address, Width::byte, 0x41); add(0x39396, Width::word, 1);
            }
            const auto high = new_name ? 0U : ((team - 1U) * 8U) & 0xff00U;
            const auto sum = (high + (*record)[2] + *count - (new_name ? 1U : 0U)) & 0xffffU;
            const bool overflow = (sum & 0xffU) >= 0xc9U;
            add(address + 2U, Width::byte, overflow ? 200U : sum & 0xffU);
            remaining = overflow ? (sum - 200U) & 0xffffU : 0U;
            next_timer = overflow ? 4U : 0U;
            if (overflow) status = 2;
        }
    } else next_timer = 0;
    add(0x2e433, Width::byte, status); add(0x19d5c, Width::word, remaining); add(0x19d66, Width::word, next_timer);
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = generation; result.pulse = pulse; result.team = team; result.remaining = remaining;
    result.status = status; result.stop_before_address = 0x22fc0; result.accepted = true;
    memory = std::move(next);
    return result;
}
} // namespace deuteros_second_training_detail

// Non-expiring $23ca8 delivery already clears the idle first queue
// and its status. Continue directly at $22f28 without ticking it again.
[[nodiscard]] inline DeuterosSecondTrainingQueueEon advance_deuteros_second_training_queue(
    const DeuterosAmigaResearchTurnDeliveryEon& delivery, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!delivery.accepted || delivery.original_execution_observed || !delivery.caller_event
        || delivery.stop_before_address != 0x23cda || read(memory, 0x19d5a, 2) != 0
        || read(memory, 0x19d64, 2) != 0) return {};
    return deuteros_second_training_detail::advance(delivery.generation, delivery.pulse,
        0x22f28, 0, memory);
}

[[nodiscard]] inline DeuterosSecondTrainingQueueEon advance_deuteros_second_training_queue(
    const DeuterosActiveTrainingQueueEon& first, NativeRuntimeMemory& memory) {
    if (!first.accepted || first.original_execution_observed) return {};
    return deuteros_second_training_detail::advance(first.generation, first.pulse,
        first.stop_before_address, first.status, memory);
}

[[nodiscard]] inline DeuterosSecondTrainingQueueEon advance_deuteros_second_training_queue(
    const DeuterosActiveTrainingResumeEon& first, NativeRuntimeMemory& memory) {
    if (!first.accepted || first.original_execution_observed) return {};
    return deuteros_second_training_detail::advance(first.generation, first.pulse,
        first.stop_before_address, first.status, memory);
}
} // namespace eon
