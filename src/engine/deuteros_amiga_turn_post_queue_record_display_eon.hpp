#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_command_eon.hpp"
#include "engine/deuteros_amiga_display_prepare_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueRecordDisplayEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// The command-seven caller at $3617e uses the common display preparation
// routine. Return to the caller's RTS without inferring the next caller.
[[nodiscard]] inline DeuterosTurnPostQueueRecordDisplayEon advance_deuteros_turn_post_queue_record_display(
    const DeuterosTurnPostQueueScanEon& queue, NativeRuntimeMemory& memory) {
    DeuterosTurnPostQueueRecordDisplayEon result;
    auto next = memory;
    const auto command = advance_deuteros_turn_post_queue_record_command(queue, next);
    if (!command.accepted) { result.error = command.error; return result; }
    result.index = queue.index;
    if (command.stop_before_address != 0x3617e) {
        result.accepted = true; result.stop_before_address = command.stop_before_address;
        memory = std::move(next);
        return result;
    }
    using namespace deuteros_action_button_detail;
    if (read(next, 0x39396, 2) != 7 || !prepare_deuteros_amiga_display(next, result.error)) {
        if (result.error.empty()) result.error = "Deuteros post-queue display command is unowned";
        return result;
    }
    result.accepted = true; result.stop_before_address = 0x36186;
    memory = std::move(next);
    return result;
}

} // namespace eon
