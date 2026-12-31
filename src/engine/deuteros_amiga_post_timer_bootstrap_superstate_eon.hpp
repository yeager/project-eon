#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_reset_eon.hpp"
#include "engine/deuteros_amiga_bootstrap_exec_policy.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapSuperStateEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t active_stack = 0, saved_supervisor_stack = 0, next_d0 = 0, stop_before_address = 0;
};

// Eon's virtual processor-mode policy supplies the supervisor stack.
// The literal at $1280e is loaded before the second Exec call.
[[nodiscard]] inline DeuterosPostTimerBootstrapSuperStateEon
advance_deuteros_post_timer_bootstrap_superstate(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerBootstrapSuperStateEon out;
    const auto reset = begin_deuteros_post_timer_bootstrap_reset(handoff, memory);
    const auto base = read(memory, 4, 4);
    const auto code = memory.read_linear_range(0x12800, 34);
    if (!reset || !base || !code) { out.error = "Bootstrap reset is unavailable"; return out; }
    // Tokens are virtual policy resources, never observed Amiga allocations.
    auto policy = DeuterosAmigaBootstrapExecPolicy::begin(
        {handoff.generation, *base, reset->stack_top, 0x7fff0, 0x1100, 0x1200, 0x1300,
            0x1400, 0, 0}, *code, memory);
    if (!policy || !policy->super_state(reset->next_call, -0x96, *base)) {
        out.error = "Bootstrap SuperState policy rejected its owned caller"; return out;
    }
    out.generation = handoff.generation;
    out.active_stack = policy->state().a7;
    out.saved_supervisor_stack = *policy->state().d0;
    out.next_d0 = 0x7ff00;
    out.stop_before_address = 0x12818;
    out.accepted = true;
    return out;
}

} // namespace eon
