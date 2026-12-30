#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_scan_return_eon.hpp"

namespace eon {

struct DeuterosPostShipStatusScanEon {
    bool accepted = false;
    std::string error;
    DeuterosPostShipGroupEon caller;
    std::uint32_t index = 0, argument = 0, stop_before_address = 0;
};

// $360fe forms A1=ship+$7e, then reads 2(A1), at ship+$80. $36130 then
// scans four words at +132, preserving the original ship pointer.
[[nodiscard]] inline DeuterosPostShipStatusScanEon advance_deuteros_post_ship_status_scan(
    const DeuterosPostShipGroupEon& caller, const NativeRuntimeMemory& memory, unsigned start = 0) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipStatusScanEon out;
    if (!caller.accepted || caller.stop_before_address != 0x360fe || !caller.id || caller.id > 98
        || start > 4 || !matches(memory, 0x360fe, 0x32, "aa3cd16816e9c94014c25719b08c7e57f051aa6657a72af9556fb07c62605749")
        || !matches(memory, 0x36130, 0x58, "2242d72283cf029ed18f8c640fc35417c711284753aded5cbf29b3c0dec4adb0")) {
        out.error = "Post-ship status scan lacks its owned caller or source";
        return out;
    }
    const auto ship = 0x13810U + (caller.id - 1U) * 0xf6U;
    const auto kind = read(memory, ship + 0x80U, 1);
    if (!kind || *kind) {
        out.error = "Post-ship status scan requires the separate status service";
        return out;
    }
    out.caller = caller;
    for (unsigned i = start; i < 4; ++i) {
        const auto word = read(memory, ship + 0x84U + 2U * i, 2);
        if (!word) { out.error = "Post-ship status queue is unowned"; return out; }
        if (*word) {
            out.index = i; out.argument = *word; out.stop_before_address = 0x36188; out.accepted = true;
            return out;
        }
    }
    const auto first = read(memory, ship, 2);
    if (!first) { out.error = "Post-ship status first word is unowned"; return out; }
    out.index = 4;
    if (*first && !(*first & 0x8000U)) {
        out.argument = *first; out.stop_before_address = 0x36188;
    } else out.stop_before_address = 0x36156;
    out.accepted = true;
    return out;
}

// Resume only arguments whose low byte causes $36188 to return at once.
[[nodiscard]] inline DeuterosPostShipStatusScanEon resume_deuteros_post_ship_status_scan_ignored(
    const DeuterosPostShipStatusScanEon& scan, const NativeRuntimeMemory& memory) {
    DeuterosPostShipStatusScanEon out;
    const auto low = scan.argument & 0xffU;
    if (!scan.accepted || scan.stop_before_address != 0x36188 || (low && low < 0x80U)) {
        out.error = "Post-ship status queue requires its display service";
        return out;
    }
    if (scan.index == 4) {
        out = scan; out.stop_before_address = 0x36156; return out;
    }
    return advance_deuteros_post_ship_status_scan(scan.caller, memory, scan.index + 1U);
}

} // namespace eon
