#pragma once

#include "engine/deuteros_amiga_training_no_change_return_eon.hpp"

#include <cassert>

namespace eon::test {

// Use the caller's live state at an unchanged adjustment boundary.
inline void check_deuteros_amiga_training_no_change_return(
    const DeuterosAmigaTrainingAdjustmentEonResult& adjustment,
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const NativeRuntimeMemory& memory) {
    const auto checksum = memory.checksum();
    auto invalid = adjustment;
    invalid.changed = true;
    assert(!advance_deuteros_amiga_training_no_change_return(invalid, selection, memory).accepted);
    const auto result = advance_deuteros_amiga_training_no_change_return(adjustment, selection, memory);
    assert(result.accepted && !result.original_execution_observed
        && result.generation == adjustment.generation && result.host_event_count == adjustment.host_event_count);
    const auto gate = deuteros_action_button_detail::read(memory, 0x222be, 1);
    assert(gate && result.stop_before_address == (*gate ? 0x223aaU : 0x22398U)
        && result.next_target == (*gate ? 0U : 0x20aa6U) && memory.checksum() == checksum);
}

} // namespace eon::test
