#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_display_eon.hpp"

namespace eon {

struct DeuterosPostShipRemoveScanEon {
    bool accepted = false;
    std::string error;
    DeuterosPostShipGroupEon caller;
    std::uint32_t argument = 0, stop_before_address = 0;
};

// $36262 scans exactly one word. A $c000 tag calls $36188 with
// the low fourteen bits, whose low byte must be positive for UI work.
[[nodiscard]] inline DeuterosPostShipRemoveScanEon advance_deuteros_post_ship_remove_scan(
    const DeuterosPostShipGroupEon& group, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipRemoveScanEon out;
    if (!group.accepted || group.stop_before_address != 0x36262 || !group.id || group.id > 98
        || !matches(memory, 0x36262, 0x24, "fd5db77ea6827721d5ddcbfeed629d3dcf57e1eeab3ad820e674e648d8031413")) {
        out.error = "Post-ship removal scan lacks its owned caller or source";
        return out;
    }
    const auto word = read(memory, 0x1a376U + (group.id - 1U) * 24U + 22U, 2);
    if (!word) { out.error = "Post-ship removal scan word is unowned"; return out; }
    out.caller = group;
    const auto argument = *word & 0x3fffU;
    if ((*word & 0xc000U) == 0xc000U) {
        out.argument = argument;
        out.stop_before_address = 0x36188;
    } else {
        out.stop_before_address = 0x36288;
    }
    out.accepted = true;
    return out;
}

} // namespace eon
