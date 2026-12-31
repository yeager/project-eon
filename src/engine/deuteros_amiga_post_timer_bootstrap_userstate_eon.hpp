#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_superstate_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapUserStateEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t active_stack = 0, supervisor_stack = 0, stop_before_address = 0;
};

// Recreate the same virtual mode policy, then apply UserState and the
// dispatcher's two local stores before the BSR to $128b4.
[[nodiscard]] inline DeuterosPostTimerBootstrapUserStateEon
advance_deuteros_post_timer_bootstrap_userstate(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapSuperStateEon& super, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapUserStateEon out;
    const auto reset = begin_deuteros_post_timer_bootstrap_reset(handoff, memory);
    const auto base = read(memory, 4, 4);
    const auto code = memory.read_linear_range(0x12800, 34);
    const auto profile = read(memory, 0x12ffc, 4);
    const auto controller = read(memory, 0x12ff8, 4);
    if (!reset || !base || !code || !profile || !controller
        || !super.accepted || super.generation != handoff.generation
        || super.stop_before_address != 0x12818 || super.active_stack != reset->stack_top
        || super.saved_supervisor_stack != 0x7fff0 || super.next_d0 != 0x7ff00
        || !matches(memory, 0x12a4e, 28, "0d987c03f02053576c609c61d047314734a51df9177ca4839d63d358197afeef")) {
        out.error = "Bootstrap UserState lacks its owned mode or dispatcher"; return out;
    }
    auto policy = DeuterosAmigaBootstrapExecPolicy::begin(
        {handoff.generation, *base, reset->stack_top, 0x7fff0, 0x1100, 0x1200, 0x1300,
            0x1400, 0, 0}, *code, memory);
    if (!policy || !policy->super_state(0x1280a, -0x96, *base)
        || !policy->user_state(0x12818, -0x9c, *base, super.next_d0)) {
        out.error = "Bootstrap UserState policy rejected its caller"; return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-bootstrap-dispatch-"
        + std::to_string(handoff.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12a34}, W::word,
            NativeRuntimeByteOrder::big_endian, *profile & 0xffffU},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12822}, W::longword,
            NativeRuntimeByteOrder::big_endian, *controller}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation;
    out.active_stack = policy->state().a7;
    out.supervisor_stack = policy->state().ssp;
    out.stop_before_address = 0x128be;
    out.accepted = true;
    return out;
}

} // namespace eon
