#pragma once

#include "engine/deuteros_amiga_turn_post_queue_resume_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueCompleteEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// The completed $35e02 loop returns to $23d2e. Follow the local
// mode and pending-display tests up to the next service boundary.
[[nodiscard]] inline DeuterosTurnPostQueueCompleteEon advance_deuteros_turn_post_queue_complete(
    const DeuterosTurnPostQueueScanEon& queue, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueCompleteEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!queue.accepted || queue.original_execution_observed || queue.index != 160
        || queue.stop_before_address != 0x23d2e
        || !matches(memory, 0x23d2e, 0x50, "eedf2b390edb6dae49271c7cda0bd9102cfb80ac13c17f23bc134c8be70a9a62"))
        return reject("Deuteros completed queue lacks its owned return or source");
    const auto mode = read(memory, 0x1c370, 1), gate = read(memory, 0x1c372, 1);
    if (!mode || !gate) return reject("Deuteros completed queue mode is unowned");
    if (*mode < 5 && !*gate) result.stop_before_address = 0x23d40;
    else {
        const auto first = read(memory, 0x1c2d6, 1);
        if (!first) return reject("Deuteros completed queue first display flag is unowned");
        if (*first) result.stop_before_address = 0x23d62;
        else {
            const auto second = read(memory, 0x1c2d0, 1);
            if (!second) return reject("Deuteros completed queue second display flag is unowned");
            result.stop_before_address = *second ? 0x23d74U : 0x23d7eU;
        }
    }
    result.accepted = true;
    return result;
}

} // namespace eon
