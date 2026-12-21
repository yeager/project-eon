#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_clear_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueRecordCommandEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $36162 prepares command seven using the cleared record's category.
// The called display service is a separate boundary.
[[nodiscard]] inline DeuterosTurnPostQueueRecordCommandEon advance_deuteros_turn_post_queue_record_command(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueRecordCommandEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (queue.index >= 160 || !matches(memory, 0x36162, 0x24,
            "7f19c43dd1edbe2faa2cddd8d68642827b6be46bb4400580dff2181cc32afcdd"))
        return reject("Deuteros post-queue command source is unowned");
    // The clear path removes the mapping, so retain it before advancing.
    const auto mapping = read(memory, 0x1965aU + queue.index, 1);
    auto next = memory;
    const auto cleared = advance_deuteros_turn_post_queue_record_clear(queue, next);
    if (!cleared.accepted) return reject(cleared.error);
    result.index = queue.index;
    if (cleared.stop_before_address != 0x36162) {
        result.accepted = true; result.stop_before_address = cleared.stop_before_address;
        memory = std::move(next);
        return result;
    }
    if (!mapping || !*mapping || *mapping > 98)
        return reject("Deuteros post-queue command mapping is unowned");
    const auto category = read(next, 0x13810U + (*mapping - 1U) * 0xf6U + 0xefU, 1);
    if (!category) return reject("Deuteros post-queue command category is unowned");
    using Width = MemoryTransferElementWidth;
    const auto applied = next.apply({"deuteros-post-queue-command-" + std::to_string(next.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x39396}, Width::word, NativeRuntimeByteOrder::big_endian, 7},
         {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939a}, Width::word, NativeRuntimeByteOrder::big_endian, *category},
         {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939c}, Width::word, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    result.accepted = true; result.stop_before_address = 0x3617e;
    memory = std::move(next);
    return result;
}

} // namespace eon
