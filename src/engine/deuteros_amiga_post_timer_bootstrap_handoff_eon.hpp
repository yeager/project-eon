#pragma once

#include "engine/deuteros_amiga_post_timer_view_exec_cleanup_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapHandoffEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t disk_request = 0, mode = 0, stop_before_address = 0;
};

// $38046 follows the completed $38042 call to $37f9a.
[[nodiscard]] inline DeuterosPostTimerBootstrapHandoffEon handoff_deuteros_restored_view_bootstrap(
    const DeuterosPostTimerViewRestoreEon& view, const DeuterosPostTimerViewExecCleanupEon& cleanup,
    std::uint64_t generation, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapHandoffEon out;
    const auto request = read(memory, 0x206a0, 4);
    if (!view.accepted || view.restoration_required || view.caller_address != 0x3803e
        || view.stop_before_address != 0x38042 || !cleanup.accepted || !cleanup.eon_cleanup_applied
        || cleanup.original_execution_observed || cleanup.generation != generation || cleanup.stop_before_address != 0x38032
        || !generation || view.generation != generation || !request || *request != 0x205e4
        || read(memory, 0x12ff4, 4) != view.display_base || view.display_base == 0x8ab00
        || !matches(memory, 0x38042, 4, "3cb1720a9358f1a7ac80c19b9e1a3467ffee415edc9e16e3104dc74c6f006b48")
        || !matches(memory, 0x38046, 0x1c, "cf80103d5a580dc1e59f1090169c769a66a5d34c1112f14456e00713f1d078da")) {
        out.error = "Restored bootstrap handoff lacks its owned caller or display";
        return out;
    }
    const auto applied = memory.apply({"deuteros-restored-bootstrap-handoff-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff8}, W::longword,
            NativeRuntimeByteOrder::big_endian, *request},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ffc}, W::longword,
            NativeRuntimeByteOrder::big_endian, 4}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = generation; out.disk_request = *request; out.mode = 4;
    out.stop_before_address = 0x12800; out.accepted = true;
    return out;
}

} // namespace eon
