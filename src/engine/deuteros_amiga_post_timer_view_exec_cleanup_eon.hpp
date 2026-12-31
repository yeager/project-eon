#pragma once

#include "engine/deuteros_amiga_post_timer_view_input_return_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewExecCleanupEon {
    bool accepted = false, eon_cleanup_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    bool distinct_disk_ports = false;
    std::uint32_t stop_before_address = 0, next_call_address = 0, next_argument = 0;
    std::int16_t next_vector = 0;
};

// Eon's virtual CloseDevice/RemPort policy follows the exact source
// order. Pointer equality controls the optional second disk pair.
[[nodiscard]] inline DeuterosPostTimerViewExecCleanupEon cleanup_deuteros_restored_view_exec(
    const DeuterosPostTimerViewInputReturnEon& input, std::uint64_t generation,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerViewExecCleanupEon out;
    const auto first = read(memory, 0x20698, 4), second = read(memory, 0x2069c, 4);
    if (!input.accepted || !input.eon_remove_requested || input.original_execution_observed
        || !generation || input.generation != generation || input.stop_before_address != 0x37fd8
        || input.next_call_address != 0x37fd8 || input.next_argument != 0x1eefa || input.next_vector != -450
        || !first || !second || !*first || !*second
        || !matches(memory, 0x37fd8, 0x3e, "63f2462786dd55c91a01ef025c9c75b0ffd0b3b09a6da826139e96875fca3a44")) {
        out.error = "Restored view cleanup lacks its owned calls or port pointers";
        return out;
    }
    out.generation = generation; out.distinct_disk_ports = *first != *second;
    out.next_call_address = out.stop_before_address = 0x38032;
    out.next_argument = 0x205e4; out.next_vector = 0;
    out.eon_cleanup_applied = out.accepted = true;
    return out;
}

} // namespace eon
