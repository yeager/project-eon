#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_scan_eon.hpp"

namespace eon {

// $36288 restores A1 to the status record. The final display header
// uses its byte at +12, then $393a0 returns to $362ac.
[[nodiscard]] inline DeuterosPostShipGroupEon finish_deuteros_post_ship_remove_scan(
    const DeuterosPostShipRemoveScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipGroupEon out;
    const auto& group = scan.caller;
    if (!scan.accepted || scan.stop_before_address != 0x36288 || !group.accepted
        || !group.id || group.id > 98
        || !matches(memory, 0x36288, 0x2e, "cf93625192e92aa54422988d6d324a9902338e5054653af08ba6298d24e55ce3")) {
        out.error = "Post-ship removal scan return lacks its owned caller or source";
        return out;
    }
    const auto value = read(memory, 0x1a376U + (group.id - 1U) * 24U + 12U, 1);
    if (!value) { out.error = "Post-ship removal display value is unowned"; return out; }
    auto next = memory;
    const auto applied = next.apply({"deuteros-post-remove-scan-header-" + std::to_string(next.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x39396}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 4},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939a}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, *value},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939c}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    if (!prepare_deuteros_amiga_display(next, out.error)) return out;
    out = group; out.stop_before_address = 0x362ac;
    memory = std::move(next);
    return out;
}

// $36188 immediately returns for zero or negative low-byte arguments.
// Other arguments require the separate queue/display service.
[[nodiscard]] inline DeuterosPostShipRemoveScanEon resume_deuteros_post_ship_remove_ignored(
    const DeuterosPostShipRemoveScanEon& scan) {
    DeuterosPostShipRemoveScanEon out;
    if (!scan.accepted || scan.stop_before_address != 0x36188
        || ((scan.argument & 0xffU) > 0 && (scan.argument & 0xffU) < 0x80U)) {
        out.error = "Post-ship nested queue argument requires its display service";
        return out;
    }
    out = scan; out.stop_before_address = 0x36288;
    return out;
}

// The scan executes one iteration only. Preserve its original caller
// while the nested $36188 argument uses the queue and display services.
[[nodiscard]] inline DeuterosPostShipRemoveScanEon resume_deuteros_post_ship_remove_nested(
    const DeuterosPostShipRemoveScanEon& scan, NativeRuntimeMemory& memory) {
    DeuterosPostShipRemoveScanEon out;
    const auto id = scan.argument & 0xffU;
    if (!scan.accepted || scan.stop_before_address != 0x36188 || !id || id >= 0x80 || id > 98
        || scan.argument != id
        || !scan.caller.accepted || scan.caller.stop_before_address != 0x36262) {
        out.error = "Post-ship nested queue lacks its owned argument or caller";
        return out;
    }
    auto next = memory;
    auto nested = scan.caller;
    nested.id = id;
    nested.stop_before_address = 0x3625c;
    const auto queued = advance_deuteros_post_ship_remove_queue(nested, next);
    if (!queued.accepted) { out.error = queued.error; return out; }
    const auto displayed = advance_deuteros_post_ship_remove_display(queued, next);
    if (!displayed.accepted) { out.error = displayed.error; return out; }
    out = scan; out.stop_before_address = 0x36288;
    memory = std::move(next);
    return out;
}

// $362ac restores A0, the saved low words of D0/D1, and A1 before
// returning from $36210. The $360f8 caller resumes at $360fe.
[[nodiscard]] inline DeuterosPostShipGroupEon return_deuteros_post_ship_remove(
    const DeuterosPostShipGroupEon& display, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipGroupEon out;
    if (!display.accepted || display.stop_before_address != 0x362ac
        || !display.id || display.id > 98
        || !matches(memory, 0x362ac, 0xa, "9a3dbef2a83c1555e2ddebe89d6254f8e514289d81a49778c0a0ebac20ee25fe")
        || !matches(memory, 0x360f8, 8, "687279cfb3bd82bf6b3fa7d328b1ecf72fc309e9aa88070309adfcf52964886a")) {
        out.error = "Post-ship removal return lacks its owned caller or source";
        return out;
    }
    out = display; out.stop_before_address = 0x360fe;
    return out;
}

} // namespace eon
