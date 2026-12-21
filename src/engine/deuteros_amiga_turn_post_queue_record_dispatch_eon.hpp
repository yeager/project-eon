#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_status_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueRecordDispatchEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $360d0 checks the mapped record's local flags. Stop at any called
// service; otherwise follow the record flag to the next dispatch.
[[nodiscard]] inline DeuterosTurnPostQueueRecordDispatchEon advance_deuteros_turn_post_queue_record_dispatch(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueRecordDispatchEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!matches(memory, 0x360d0, 0x60, "1e8ad9875cf673a808df3d640a4aebfd5ffd7471ea84154e55bafe735fa75d53"))
        return reject("Deuteros post-queue record dispatch source is unowned");
    auto next = memory;
    const auto status = advance_deuteros_turn_post_queue_record_status(queue, next);
    if (!status.accepted) return reject(status.error);
    result.index = queue.index;
    if (status.stop_before_address != 0x360d0) {
        result.accepted = true; result.stop_before_address = status.stop_before_address;
        memory = std::move(next);
        return result;
    }
    const auto mapping = read(next, 0x1965aU + queue.index, 1);
    if (!mapping || !*mapping || *mapping > 98)
        return reject("Deuteros post-queue dispatch mapping is unowned");
    const auto index = *mapping - 1U;
    const auto flag = read(next, 0x1a376U + index * 0x18U + 3U, 1);
    const auto category = read(next, 0x13810U + index * 0xf6U + 0xefU, 1);
    if (!flag || !category) return reject("Deuteros post-queue dispatch flags are unowned");
    std::uint32_t stop = 0;
    if (*flag) {
        if (*category) stop = 0x360f8;
        else {
            const auto kind = read(next, 0x1a376U + index * 0x18U + 2U, 1);
            if (!kind) return reject("Deuteros post-queue dispatch kind is unowned");
            if (*kind == 4 || *kind == 5) stop = 0x360f8;
        }
    }
    if (!stop) {
        const auto record = 0x13810U + index * 0xf6U;
        const auto mode = read(next, record + 0x80U, 1);
        if (!mode) return reject("Deuteros post-queue dispatch mode is unowned");
        if (!*mode) stop = 0x36130;
        else {
            const auto kind = read(next, record + 0x7eU, 2);
            if (!kind) return reject("Deuteros post-queue dispatch word is unowned");
            stop = (*mode & 3U) == 2 ? 0x36126U : 0x3611eU;
        }
    }
    result.accepted = true; result.stop_before_address = stop;
    memory = std::move(next);
    return result;
}

} // namespace eon
