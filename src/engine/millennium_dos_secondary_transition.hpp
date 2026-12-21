#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $05f7 finishes with the caller still at $067b. The secondary list
// schedules the next stream directly, without passing through $7985.
[[nodiscard]] inline bool is_millennium_dos_secondary_stream_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.secondary_list_active || !next.secondary_list_active
        || prior.next_instruction != 0x067b || prior.next_target != 0x05f7
        || prior.remaining != 1 || !prior.helper_segment || prior.ax != prior.f4_draw.argument)
        return false;
    const auto& a = prior.f4_draw;
    const auto& b = next.f4_draw;
    using C = MillenniumDosF4DrawCall;
    if (a.call == C::template_stream && a.return_instruction == 0x9e30
        && a.target == 0x05f7 && a.argument == 0x7c12 && a.index == 0) {
        if (b.call != C::graphics || b.index != 0 || b.target != 0x0666
            || b.argument != 0x00b7 || b.return_instruction != 0x9e3f) return false;
    } else if (a.call == C::template_stream && a.return_instruction == 0x9e7b
        && a.target == 0x05f7 && a.index < 38) {
        if (b.call != C::graphics || b.index != a.index || b.target != 0x0666
            || b.return_instruction != 0x9e7f) return false;
    } else if (a.call == C::graphics && a.target == 0x0666 && a.return_instruction == 0x9e3f
        && a.index == 0 && a.argument == 0x00b7) {
        if (b.call != C::template_stream || b.index != 0 || b.target != 0x05f7
            || b.argument != 0x7c12 || b.return_instruction != 0x9e7b) return false;
    } else if (a.call == C::graphics && a.target == 0x0666 && a.return_instruction == 0x9e7f
        && a.index < 37) {
        if (b.call != C::template_stream || b.index != a.index + 1U || b.target != 0x05f7
            || b.argument != 0x7c12 || b.return_instruction != 0x9e7b) return false;
    } else if (a.call == C::graphics && a.target == 0x0666 && a.return_instruction == 0x9e7f
        && a.index == 37) {
        return next.next_instruction == 0x9ea6 && next.next_target == 0x0b76
            && b.call == C::wait && b.index == 38;
    } else if (a.call == C::graphics && a.target == 0x0666 && a.return_instruction == 0x9fd8
        && a.index == 38 && a.argument == 0x002f) {
        return next.next_instruction == 0x9fe0 && next.next_target == 0x0bdf
            && b.call == C::complete && b.index == 38;
    } else return false;
    return next.next_instruction == 0x067b && next.next_target == 0x05f7
        && next.remaining == 1 && next.helper_segment && next.ax == b.argument
        && next.si == prior.si;
}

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
