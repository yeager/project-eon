#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_scan_eon.hpp"

namespace eon {

// $36156 clears the mapping byte through A2 and ship type at +$ee, then prepares
// command 7 using its subtype. The caller resumes at $36188's RTS.
[[nodiscard]] inline DeuterosPostShipGroupEon finish_deuteros_post_ship_status(
    const DeuterosPostShipStatusScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostShipGroupEon out;
    if (!scan.accepted || scan.stop_before_address != 0x36156 || !scan.caller.accepted
        || !scan.caller.id || scan.caller.id > 98
        || !matches(memory, 0x36156, 0x32, "07fca28ebbff5f3af01ebed9a789cf0ebec052e3769cfcf00309aeaeb29a4d6f")) {
        out.error = "Post-ship status finish lacks its owned caller or source";
        return out;
    }
    const auto ship = 0x13810U + (scan.caller.id - 1U) * 0xf6U;
    const auto subtype = read(memory, ship + 0xefU, 1);
    const auto mapping = read(memory, 0x1c270U + scan.caller.index * 2U, 2);
    if (!subtype || !mapping || *mapping >= 160 || !read(memory, 0x1965aU + *mapping, 1)
        || !read(memory, ship + 0x80U, 1)) {
        out.error = "Post-ship status finish requires its owned status";
        return out;
    }
    auto next = memory;
    const auto applied = next.apply({"deuteros-post-ship-status-finish-" + std::to_string(next.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1965aU + *mapping}, W::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, ship + 0xeeU}, W::byte, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x39396}, W::word, NativeRuntimeByteOrder::big_endian, 7},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939a}, W::word, NativeRuntimeByteOrder::big_endian, *subtype},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939c}, W::word, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    if (!prepare_deuteros_amiga_display(next, out.error)) return out;
    out = scan.caller; out.stop_before_address = 0x36184;
    memory = std::move(next);
    return out;
}

} // namespace eon
