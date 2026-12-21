#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_dispatch_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueRecordClearEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $36130 checks four local words and the signed record word before
// clearing the mapping and status byte. Nonempty service paths stop.
[[nodiscard]] inline DeuterosTurnPostQueueRecordClearEon advance_deuteros_turn_post_queue_record_clear(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueRecordClearEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!matches(memory, 0x36130, 0x32, "ca8f0dcca8026044bed12270541e470944e2b4f591783e72e646ceba8367db25"))
        return reject("Deuteros post-queue record clear source is unowned");
    auto next = memory;
    const auto dispatch = advance_deuteros_turn_post_queue_record_dispatch(queue, next);
    if (!dispatch.accepted) return reject(dispatch.error);
    result.index = queue.index;
    const auto finish = [&](std::uint32_t stop) {
        result.accepted = true; result.stop_before_address = stop;
        memory = std::move(next);
        return result;
    };
    if (dispatch.stop_before_address != 0x36130) return finish(dispatch.stop_before_address);
    const auto mapping = read(next, 0x1965aU + queue.index, 1);
    if (!mapping || !*mapping || *mapping > 98)
        return reject("Deuteros post-queue clear mapping is unowned");
    const auto record = 0x13810U + (*mapping - 1U) * 0xf6U;
    for (unsigned i = 0; i < 4; ++i) {
        const auto word = read(next, record + 0x84U + i * 2U, 2);
        if (!word) return reject("Deuteros post-queue clear word is unowned");
        if (*word) return finish(0x36140);
    }
    const auto first = read(next, record, 2);
    if (!first) return reject("Deuteros post-queue clear record is unowned");
    if (*first && !(*first & 0x8000U)) return finish(0x36150);
    const auto applied = next.apply({"deuteros-post-queue-clear-" + std::to_string(next.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1965aU + queue.index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
         {2, {NativeRuntimeAddressSpace::linear, std::nullopt, record + 0xeeU},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    return finish(0x36162);
}

} // namespace eon
