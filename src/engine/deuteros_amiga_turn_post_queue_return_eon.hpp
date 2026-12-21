#pragma once

#include "engine/deuteros_amiga_turn_post_queue_scan_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $3601a first calls the local status gate and checks the indexed bit.
// An empty mapping returns to $35e7e. Active gates remain source boundaries.
[[nodiscard]] inline DeuterosTurnPostQueueReturnEon advance_deuteros_turn_post_queue_return(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!queue.accepted || queue.original_execution_observed || queue.index >= 160
        || queue.stop_before_address != 0x35e78 || read(memory, 0x1be90U + queue.index, 1) != 0
        || !matches(memory, 0x3601a, 0x2a, "bc8ecb6c1e5f42e74fb0f656d2a1760e44ca9eee1a3d5186bbb8ad8bf7d2aea0")
        || !matches(memory, 0x3a02e, 0xa, "e6f241da53f9c3725b7d2d0b57e10db3f8f45bb165d42cb9e70902f1617d553a")
        || !matches(memory, 0x3642e, 0x18, "7f9a69a41e406f076b88820b08e3a415b5eca4305f893511008600189046948e"))
        return reject("Deuteros post-queue return lacks its owned caller or source");
    const auto flag = read(memory, 0x1c372, 1);
    if (!flag) return reject("Deuteros post-queue gate is unowned");
    result.index = queue.index;
    if (*flag) { result.accepted = true; result.stop_before_address = 0x3a038; return result; }
    const auto bit_address = 0x1970cU + queue.index / 8U;
    const auto bits = read(memory, bit_address, 1), mapping = read(memory, 0x1965aU + queue.index, 1);
    if (!bits || !mapping) return reject("Deuteros post-queue bit or mapping is unowned");
    if (*bits & (1U << (queue.index & 7U))) {
        const auto applied = memory.apply({"deuteros-post-queue-bit-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, bit_address}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, *bits & ~(1U << (queue.index & 7U))}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.accepted = true;
    result.stop_before_address = *mapping ? 0x36044U : 0x35e7eU;
    return result;
}

} // namespace eon
