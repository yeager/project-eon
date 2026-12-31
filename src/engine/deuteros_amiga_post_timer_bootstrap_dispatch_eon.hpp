#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_open_device_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapDispatchEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t d0 = 0, call = 0, target = 0, return_address = 0;
};

// ADF $2e6a, 20 bytes, SHA-256
// bedb8bc8fe1f8e906c074b54fa78bcf9fb5ecfba6a8708099258ea392f30e2b5.
// The comparison uses the low word of the live display cell.
[[nodiscard]] inline DeuterosPostTimerBootstrapDispatchEon
advance_deuteros_post_timer_bootstrap_dispatch(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapOpenDeviceEon& opened, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerBootstrapDispatchEon out;
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !opened.accepted
        || opened.generation != handoff.generation || opened.stop_before_address != 0x12a6a
        || read(memory, 0x1283a, 4) != opened.device || read(memory, 0x1283e, 4) != opened.unit
        || read(memory, 0x12856, 4) != 0xffffffffU || read(memory, 0x12844, 1) != 0) {
        out.error = "Bootstrap dispatcher lacks its owned OpenDevice return"; return out;
    }
    const auto code = memory.read_linear_range(0x12a6a, 20);
    const auto display = read(memory, 0x12ff4, 4);
    if (!code) { out.error = "Bootstrap dispatcher is unowned"; return out; }
    const auto branch = evaluate_deuteros_amiga_bootstrap_dispatch(*code, display);
    if (!branch) { out.error = "Bootstrap dispatcher source or display is unavailable"; return out; }
    out.generation = handoff.generation; out.d0 = branch->d0;
    out.call = branch->call_address; out.target = branch->target; out.return_address = branch->return_address;
    out.accepted = true;
    return out;
}

} // namespace eon
