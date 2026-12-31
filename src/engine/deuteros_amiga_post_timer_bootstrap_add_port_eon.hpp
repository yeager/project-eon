#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_find_task_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapAddPortEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, port = 0, stop_before_address = 0;
};

// AddPort is an Eon virtual registration. Publish the caller's pointer
// stores only after the registration accepts the owned port fields.
[[nodiscard]] inline DeuterosPostTimerBootstrapAddPortEon
advance_deuteros_post_timer_bootstrap_add_port(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapFindTaskEon& task, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapAddPortEon out;
    const auto reset = begin_deuteros_post_timer_bootstrap_reset(handoff, memory);
    const auto base = read(memory, 4, 4);
    const auto code = memory.read_linear_range(0x12800, 34);
    if (!reset || !base || !code || !task.accepted || task.generation != handoff.generation
        || task.stop_before_address != 0x128ea || task.port != 0x1285e || task.task != 0x1100
        || !matches(memory, 0x128b4, 54, "d43a29fe6eb075f7d808d7c95c1f9a1991f93dde24a11961fda18248c5953615")) {
        out.error = "Bootstrap AddPort lacks its owned task or caller"; return out;
    }
    auto policy = DeuterosAmigaBootstrapExecPolicy::begin(
        {handoff.generation, *base, reset->stack_top, 0x7fff0, task.task, 0x1200, 0x1300,
            0x1400, 0, 0}, *code, memory);
    if (!policy || !policy->super_state(0x1280a, -0x96, *base)
        || !policy->user_state(0x12818, -0x9c, *base, 0x7ff00)
        || policy->find_current_task(0x128be, -0x126, *base, 0) != task.task
        || !policy->add_port(0x128ea, -0x162, *base, task.port, memory)) {
        out.error = "Bootstrap virtual port rejected"; return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-add-port-" + std::to_string(handoff.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12822}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x12826},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12834}, W::longword,
            NativeRuntimeByteOrder::big_endian, task.port}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation; out.request = 0x12826; out.port = task.port;
    out.stop_before_address = 0x12910; out.accepted = true;
    return out;
}

} // namespace eon
