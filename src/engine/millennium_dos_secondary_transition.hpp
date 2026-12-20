#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// These predicates describe the local $9f1d transitions. The native process
// separately verifies generation, segment, ownership and map navigation.
[[nodiscard]] inline bool is_millennium_dos_secondary_start_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    return prior.next_instruction == 0x9f1d && !prior.next_target
        && !prior.secondary_special_active && !checkpoint.secondary_special_active && checkpoint.secondary_list_active
        && checkpoint.next_instruction == 0x9fcd && checkpoint.next_target == 0x9dd5;
}

[[nodiscard]] inline bool is_millennium_dos_secondary_completed_return_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    return prior.next_instruction == 0x9f1d && !prior.next_target
        && !prior.secondary_special_active && !checkpoint.secondary_special_active && !checkpoint.secondary_list_active
        && checkpoint.map_research_panel && checkpoint.next_instruction == 0x7fd0
        && checkpoint.next_target == 0x0bd7;
}

} // namespace eon
