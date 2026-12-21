#pragma once

#include "engine/deuteros_amiga_turn_post_queue_status_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueCleanupEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $36078 converts the mapping to a zero-based index and, on the
// unmarked path, clears the corresponding bit in the group word.
// The record continuation at $3609c remains a separate boundary.
[[nodiscard]] inline DeuterosTurnPostQueueCleanupEon advance_deuteros_turn_post_queue_cleanup(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueCleanupEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!matches(memory, 0x36078, 0x24, "c039a0777cc2118b0171a7baf74d15168f6621725c4596a27583cc8c950c26b1"))
        return reject("Deuteros post-queue cleanup source is unowned");
    const auto bits = queue.index < 160 ? read(memory, 0x1970cU + queue.index / 8U, 1) : std::nullopt;
    if (!bits) return reject("Deuteros post-queue cleanup bit is unowned");
    const bool marked = (*bits & (1U << (queue.index & 7U))) != 0;
    auto next = memory;
    const auto status = advance_deuteros_turn_post_queue_status(queue, next);
    if (!status.accepted) return reject(status.error);
    result.index = queue.index;
    if (status.stop_before_address != 0x36078) {
        result.accepted = true; result.stop_before_address = status.stop_before_address;
        memory = std::move(next);
        return result;
    }
    auto remaining = queue.index;
    unsigned group = 0;
    for (; group < 9; ++group) {
        const auto size = read(next, 0x1c3b8U + group, 1);
        if (!size) return reject("Deuteros post-queue cleanup group is unowned");
        if (remaining < *size) break;
        remaining -= *size;
    }
    const auto mapping = read(next, 0x1965aU + queue.index, 1);
    if (group == 9 || !mapping || !*mapping || *mapping > 98)
        return reject("Deuteros post-queue cleanup mapping is unowned");
    const auto base = read(next, 0x19646U + group * 2U, 2);
    if (!base) return reject("Deuteros post-queue cleanup base is unowned");
    if (!marked) {
        const auto bit = ((*mapping - 1U) - *base) & 31U;
        const auto at = 0x13024U + group * 2U;
        const auto word = read(next, at, 2);
        if (!word) return reject("Deuteros post-queue cleanup word is unowned");
        // BCLR on a data register uses a modulo-32 bit number. The
        // following word store discards changes above bit 15.
        const auto updated = (*word & ~(std::uint32_t{1} << bit)) & 0xffffU;
        const auto applied = next.apply({"deuteros-post-queue-word-" + std::to_string(next.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, updated}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.accepted = true; result.stop_before_address = 0x3609c;
    memory = std::move(next);
    return result;
}

} // namespace eon
