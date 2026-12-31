#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_request_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapRequestReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, exec_base = 0, call_address = 0, stop_before_address = 0;
    std::int16_t vector = 0;
};

// $12954 is the local RTS to $12a82. The Eon continuation projects
// caller stores after the service boundary without asserting a DoIO result.
// ADF $2d50/6 SHA-256 6aa93178b1b30cc5dde7f04587e82d281d93766a2ff7179617121abecf22456d.
// ADF $2e82/16 SHA-256 921c3c53477e9c58a9f8686da4f31668719ba46e0f745bcf883343de0902200e.
[[nodiscard]] inline DeuterosPostTimerBootstrapRequestReturnEon
resume_deuteros_post_timer_bootstrap_request(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapRequestEon& request, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapRequestReturnEon out;
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !request.accepted
        || request.generation != handoff.generation || request.stop_before_address != 0x12950
        || request.request != 0x12826 || read(memory, 0x12822, 4) != request.request
        || read(memory, 4, 4) != request.exec_base || !request.exec_base
        || read(memory, request.request + 36, 4) != 1 || read(memory, request.request + 28, 2) != 9
        || read(memory, request.request + 30, 1) != 0
        || !matches(memory, 0x12950, 6, "6aa93178b1b30cc5dde7f04587e82d281d93766a2ff7179617121abecf22456d")
        || !matches(memory, 0x12a82, 16, "921c3c53477e9c58a9f8686da4f31668719ba46e0f745bcf883343de0902200e")) {
        out.error = "Bootstrap request return lacks its owned command"; return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-bootstrap-request-return-"
        + std::to_string(handoff.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, request.request + 28}, W::word,
            NativeRuntimeByteOrder::big_endian, 0x8005},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, request.request + 30}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation; out.request = request.request; out.exec_base = request.exec_base;
    out.call_address = out.stop_before_address = 0x12a92; out.vector = -0x1c8; out.accepted = true;
    return out;
}

} // namespace eon
