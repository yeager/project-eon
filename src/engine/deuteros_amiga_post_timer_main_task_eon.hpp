#pragma once

#include "engine/deuteros_amiga_post_timer_main_display_prefix_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainTaskEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t task = 0, port = 0, stop_before_address = 0;
};

// $217d8 calls the task initializer. FindTask(NULL) is the same narrow
// Eon-owned opaque task policy used by bootstrap. No OS task layout is claimed.
// ADF $6fd8/6 SHA-256 914d157e05a74324144b2256656f70f3d936388948a96cddaa1a13520ad9bec3
// ADF $6194/$4c SHA-256 f4e53efe9f9c0eea480edc4bbf1910a2bcbac4e95848dee1a527b28df30733ff
[[nodiscard]] inline DeuterosPostTimerMainTaskEon
advance_deuteros_post_timer_main_task(const DeuterosPostTimerMainDisplayPrefixEon& display,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainTaskEon out;
    const auto exec = read(memory, 4, 4);
    if (!display.accepted || display.original_execution_observed || display.stop_before_address != 0x217d8
        || !exec || !*exec || (*exec & 1U) || *exec >= 0x1000000U
        || !matches(memory, 0x217d8, 6, "914d157e05a74324144b2256656f70f3d936388948a96cddaa1a13520ad9bec3")
        || !matches(memory, 0x20994, 0x4c, "f4e53efe9f9c0eea480edc4bbf1910a2bcbac4e95848dee1a527b28df30733ff")) {
        out.error = "Main FindTask lacks its owned caller or Exec base"; return out;
    }
    constexpr std::uint32_t task = 0x1100;
    const auto applied = memory.apply({"deuteros-main-find-task-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2095e}, W::longword, NativeRuntimeByteOrder::big_endian, 0x20982},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2095d}, W::byte, NativeRuntimeByteOrder::big_endian, 0x7f},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2095c}, W::byte, NativeRuntimeByteOrder::big_endian, 4},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20963}, W::byte, NativeRuntimeByteOrder::big_endian, 1},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20964}, W::longword, NativeRuntimeByteOrder::big_endian, task}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.task = task; out.port = 0x20954; out.stop_before_address = 0x209ca;
    out.accepted = true;
    return out;
}

} // namespace eon
