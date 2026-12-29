#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// The map stack executes the intermediate hit, cursor and video services
// together. These receipts are accepted at the caller boundary.
[[nodiscard]] inline bool is_millennium_dos_map_target_commit(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    if (!prior.generation || !prior.game_segment || checkpoint.generation != prior.generation
        || checkpoint.game_segment != prior.game_segment || !prior.eon_owned || !checkpoint.eon_owned
        || prior.original_execution_observed || checkpoint.original_execution_observed
        || !checkpoint.map_navigation) return false;
    const bool callback = prior.next_instruction == 0x760f && prior.next_target == 0x7610
        && checkpoint.next_instruction == 0xb88e && checkpoint.next_target == 0x4bf7
        && ((checkpoint.ax == 0 && checkpoint.cx == 0xb886)
            || (checkpoint.ax == 1 && checkpoint.cx == 0xb88a))
        && checkpoint.target_order_map_alias == prior.target_order_map_alias;
    const bool resumed = prior.next_instruction == 0x76e8
        && (prior.next_target == 0xb886 || prior.next_target == 0xb88a)
        && checkpoint.next_instruction == 0xb88e && checkpoint.next_target == 0x4bf7
        && checkpoint.cx == prior.next_target && checkpoint.ax == (prior.next_target == 0xb88a);
    const bool screen = prior.map_navigation && prior.next_instruction == 0xb88e && prior.next_target == 0x4bf7
        && checkpoint.next_instruction == 0xb891 && !checkpoint.next_target
        && prior.ax <= 1 && checkpoint.ax == prior.ax
        && checkpoint.target_order_map_alias == prior.target_order_map_alias;
    const bool confirmation = prior.map_navigation && prior.next_instruction == 0xb891 && !prior.next_target
        && !checkpoint.next_target && !checkpoint.target_order_map_alias
        && ((checkpoint.next_instruction == 0xb0fe && !checkpoint.ax)
            || (checkpoint.next_instruction == 0xb8b3 && checkpoint.ax == 1));
    const bool cancel = prior.map_navigation && prior.next_instruction == 0xb8b3
        && !prior.next_target && prior.ax == 1 && checkpoint.ax == 1
        && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76
        && checkpoint.target_order_map_resume;
    return callback || resumed || screen || confirmation || cancel;
}

} // namespace eon
