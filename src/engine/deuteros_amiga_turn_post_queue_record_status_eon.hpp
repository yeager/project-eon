#pragma once

#include "engine/deuteros_amiga_turn_post_queue_cleanup_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueRecordStatusEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $3609c selects a record's status index and normalizes its associated
// byte. The continuation at $360d0 is deliberately outside this step.
[[nodiscard]] inline DeuterosTurnPostQueueRecordStatusEon advance_deuteros_turn_post_queue_record_status(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueRecordStatusEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!matches(memory, 0x3609c, 0x34, "da5037c37010b188afe03a5f1f9e571a3f79ab5f0efc59bd5247fe3a8083c468"))
        return reject("Deuteros post-queue record status source is unowned");
    auto next = memory;
    const auto cleanup = advance_deuteros_turn_post_queue_cleanup(queue, next);
    if (!cleanup.accepted) return reject(cleanup.error);
    result.index = queue.index;
    if (cleanup.stop_before_address != 0x3609c) {
        result.accepted = true; result.stop_before_address = cleanup.stop_before_address;
        memory = std::move(next);
        return result;
    }
    const auto mapping = read(next, 0x1965aU + queue.index, 1);
    if (!mapping || !*mapping || *mapping > 98)
        return reject("Deuteros post-queue record mapping is unowned");
    const auto category = read(next, 0x13810U + (*mapping - 1U) * 0xf6U + 0xefU, 1);
    if (!category || *category >= 40)
        return reject("Deuteros post-queue record status index is unowned");
    const auto at = 0x19722U + *category;
    const auto value = read(next, at, 1);
    if (!value) return reject("Deuteros post-queue record status is unowned");
    const auto updated = *value < 3U ? *value : (*value >= 5U ? 1U : *value - 2U);
    const auto applied = next.apply({"deuteros-post-queue-record-status-" + std::to_string(next.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, updated}}});
    if (!applied.accepted) return reject(applied.error);
    result.accepted = true; result.stop_before_address = 0x360d0;
    memory = std::move(next);
    return result;
}

} // namespace eon
