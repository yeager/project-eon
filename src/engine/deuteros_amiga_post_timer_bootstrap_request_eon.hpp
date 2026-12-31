#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_dispatch_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapRequestEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, exec_base = 0, stop_before_address = 0;
};

// Configured BSR $12a7e enters $12932. ADF $2d32, 54 bytes,
// SHA-256 8e5d99959ad6c75d2bcb9d154d5cc3136b39d4809c726a15f3e3d88bfdc9fae7.
// The vector at $12950 remains an unexecuted device service.
[[nodiscard]] inline DeuterosPostTimerBootstrapRequestEon
prepare_deuteros_post_timer_bootstrap_request(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapDispatchEon& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapRequestEon out;
    const auto request = read(memory, 0x12822, 4), base = read(memory, 4, 4);
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !dispatch.accepted
        || dispatch.generation != handoff.generation || dispatch.call != 0x12a7e
        || dispatch.target != 0x12932 || dispatch.return_address != 0x12a82
        || read(memory, 0x12ff4, 4) != dispatch.d0 || (dispatch.d0 & 0xffffU) != 0xab00
        || !request || *request != 0x12826 || !base || !*base
        || !matches(memory, 0x12932, 54, "8e5d99959ad6c75d2bcb9d154d5cc3136b39d4809c726a15f3e3d88bfdc9fae7")) {
        out.error = "Configured bootstrap request lacks its owned caller or source"; return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-bootstrap-request-"
        + std::to_string(handoff.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 36}, W::longword,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 28}, W::word,
            NativeRuntimeByteOrder::big_endian, 9},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 30}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation; out.request = *request; out.exec_base = *base;
    out.stop_before_address = 0x12950; out.accepted = true;
    return out;
}

} // namespace eon
