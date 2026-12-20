#pragma once

#include "engine/deuteros_amiga_active_training_queue_eon.hpp"

namespace eon {

struct DeuterosActiveTrainingResumeEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t team = 0, remaining = 0, status = 0, stop_before_address = 0;
};

// Resume $22eca after the first queue's team has been resolved. New teams
// receive a name and a skill category. Stop before advancing to queue two.
[[nodiscard]] inline DeuterosActiveTrainingResumeEon
advance_deuteros_active_training_resume(const DeuterosActiveTrainingQueueEon& queue,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosActiveTrainingResumeEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto trainees = read(memory, 0x19d5a, 2), timer = read(memory, 0x19d64, 2);
    if (!queue.accepted || queue.original_execution_observed || !queue.generation || !queue.pulse
        || queue.stop_before_address != 0x22eca || queue.status != 3 || queue.remaining
        || !queue.team || queue.team > 170 || read(memory, 0x19dfc, 2) != queue.team
        || !trainees || !*trainees || timer != 1 || read(memory, 0x2e432, 1) != 3
        || !matches(memory, 0x22eca, 0x66, "5e12578cb747c79363ed1a56ab13afbc508fa1400f3baf56a44e32c97c21e765")
        || !matches(memory, 0x22dd6, 0x18, "eb0fffa3773b9e43de38565055f761c493d6b8ff4cfedc3bcd333a4505680006")
        || !matches(memory, 0x22e26, 0x60, "8e6f67fadef256013b914a083fe3bf41d0bfc4f54dff0b4adb37688aa5a030d8")
        || !matches(memory, 0x22dee, 16, "aa0a08c180d834553ce9182861e8a26b98e57c60c8d7be7e4832f0b63911f4b8")
        || !matches(memory, 0x22f28, 0x10, "7bfb25bde83aeada10f10a5364558d406d6dc1d50c36d9dae3b1e3aeefa10e44"))
        return reject("Deuteros Training resume lacks its owned queue, team or source");
    const auto address = 0x197c2U + (queue.team - 1U) * 8U;
    const auto record = memory.read_linear_range(address, 8);
    if (!record) return reject("Deuteros Training team record is unowned");
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-active-training-resume-" + std::to_string(queue.generation)
        + "-" + std::to_string(queue.pulse), true, {}};
    const auto add = [&batch](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    const bool new_name = (*record)[1] == 0;
    std::uint32_t progress = (*record)[2];
    if (new_name) {
        const auto counter = read(memory, 0x1380e, 2);
        const auto category = read(memory, 0x22dfa, 1);
        if (!counter || *counter >= 170 || !category)
            return reject("Deuteros Training name counter or skill category is unsupported");
        const auto name = *counter + 1U >= 170U ? 1U : *counter + 1U;
        add(0x1380e, Width::word, name);
        add(address + 1U, Width::byte, name);
        add(address + 6U, Width::word, 0);
        // $22e26: category $c0 has no external sprite-service call.
        add(address + 3U, Width::byte, *category); add(address, Width::byte, 0xc1);
        add(0x39396, Width::word, 1);
    }
    // MOVE.B to D1 preserves its upper byte. A newly named team has
    // D1 from $22dd6, while an existing team retains the multiply result.
    const auto high = new_name ? 0U : ((queue.team - 1U) * 8U) & 0xff00U;
    const auto sum = (high + progress + *trainees - (new_name ? 1U : 0U)) & 0xffffU;
    const bool overflow = (sum & 0xffU) >= 0xfbU;
    const auto remaining = overflow ? (sum - 250U) & 0xffffU : 0U;
    progress = overflow ? 250U : sum & 0xffU;
    add(address + 2U, Width::byte, progress);
    if (overflow) add(0x2e432, Width::byte, 2);
    add(0x19d5a, Width::word, remaining); add(0x19d64, Width::word, overflow ? 4U : 0U);
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = queue.generation; result.pulse = queue.pulse; result.team = queue.team;
    result.remaining = remaining; result.status = overflow ? 2U : 3U;
    result.stop_before_address = 0x22f28; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
