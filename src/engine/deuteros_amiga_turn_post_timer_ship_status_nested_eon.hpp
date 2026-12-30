#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_scan_eon.hpp"

namespace eon {

// $36188 preserves the outer scan registers. Only a positive low byte
// with a zero high byte is admitted for the queue service.
[[nodiscard]] inline DeuterosPostShipStatusScanEon resume_deuteros_post_ship_status_scan_nested(
    const DeuterosPostShipStatusScanEon& scan, NativeRuntimeMemory& memory) {
    DeuterosPostShipStatusScanEon out;
    if (!scan.accepted || scan.stop_before_address != 0x36188 || !scan.caller.accepted
        || !scan.argument || scan.argument > 98 || scan.index > 4) {
        out.error = "Post-ship status nested queue requires an owned byte id";
        return out;
    }
    auto next = memory;
    auto nested = scan.caller;
    nested.id = scan.argument;
    nested.stop_before_address = 0x3625c;
    const auto queue = advance_deuteros_post_ship_remove_queue(nested, next);
    if (!queue.accepted) { out.error = queue.error; return out; }
    const auto display = advance_deuteros_post_ship_remove_display(queue, next);
    if (!display.accepted) { out.error = display.error; return out; }
    if (scan.index == 4) {
        out = scan; out.stop_before_address = 0x36156;
    } else {
        out = advance_deuteros_post_ship_status_scan(scan.caller, next, scan.index + 1U);
        if (!out.accepted) return out;
    }
    memory = std::move(next);
    return out;
}

} // namespace eon
