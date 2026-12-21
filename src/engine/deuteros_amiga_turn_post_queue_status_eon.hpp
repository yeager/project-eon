#pragma once

#include "engine/deuteros_amiga_turn_post_queue_return_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueStatusEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $36044 uses the bit tested and cleared by $3601a as d6. Preserve it
// across that call, then account for the selected group. Stop before the
// separate $35c5c service or the continuation at $36078.
[[nodiscard]] inline DeuterosTurnPostQueueStatusEon advance_deuteros_turn_post_queue_status(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueStatusEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!queue.accepted || queue.original_execution_observed || queue.index >= 160
        || queue.stop_before_address != 0x35e78
        || !matches(memory, 0x36044, 0x34, "30e45b19108ea33f8d6afe084b04a506a667e688e4e90d577522cce95fd9e349"))
        return reject("Deuteros post-queue status lacks its owned caller or source");
    const auto bits = read(memory, 0x1970cU + queue.index / 8U, 1);
    if (!bits) return reject("Deuteros post-queue status bit is unowned");
    const bool marked = (*bits & (1U << (queue.index & 7U))) != 0;
    auto next = memory;
    const auto returned = advance_deuteros_turn_post_queue_return(queue, next);
    if (!returned.accepted) return reject(returned.error);
    result.index = queue.index;
    if (returned.stop_before_address != 0x36044) {
        result.accepted = true;
        result.stop_before_address = returned.stop_before_address;
        memory = std::move(next);
        return result;
    }
    // The two groups are nine bytes each. A malformed live table can
    // otherwise run the subtraction loop beyond the owned group.
    auto remaining = queue.index;
    unsigned group = 0;
    for (; group < 9; ++group) {
        const auto size = read(next, 0x1c3b8U + group, 1);
        if (!size) return reject("Deuteros post-queue status group size is unowned");
        if (remaining < *size) break;
        remaining -= *size;
    }
    if (group == 9) {
        result.accepted = true; result.stop_before_address = 0x3604c;
        memory = std::move(next);
        return result;
    }
    const auto at = 0x196faU + group + (marked ? 0U : 9U);
    const auto count = read(next, at, 1);
    if (!count) return reject("Deuteros post-queue status count is unowned");
    const auto updated = (*count - 1U) & 0xffU;
    const auto applied = next.apply({"deuteros-post-queue-count-" + std::to_string(next.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, updated}}});
    if (!applied.accepted) return reject(applied.error);
    result.accepted = true;
    result.stop_before_address = marked && !updated ? 0x36072U : 0x36078U;
    memory = std::move(next);
    return result;
}

} // namespace eon
