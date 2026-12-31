#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_userstate_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapFindTaskEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t task = 0, port = 0, stop_before_address = 0;
};

// FindTask(NULL) resolves to the Eon-owned virtual task. Project the
// following port fields and stop before AddPort.
[[nodiscard]] inline DeuterosPostTimerBootstrapFindTaskEon
advance_deuteros_post_timer_bootstrap_find_task(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapUserStateEon& user, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapFindTaskEon out;
    const auto reset = begin_deuteros_post_timer_bootstrap_reset(handoff, memory);
    const auto base = read(memory, 4, 4);
    const auto code = memory.read_linear_range(0x12800, 34);
    if (!reset || !base || !code || !user.accepted || user.generation != handoff.generation
        || user.stop_before_address != 0x128be || user.active_stack != reset->stack_top
        || user.supervisor_stack != 0x7ff00
        || read(memory, 0x12822, 4) != handoff.disk_request
        || read(memory, 0x12a34, 2) != 4
        || !matches(memory, 0x128b4, 14, "a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001")) {
        out.error = "Bootstrap FindTask lacks its owned dispatcher or caller"; return out;
    }
    constexpr std::uint32_t task_token = 0x1100;
    auto policy = DeuterosAmigaBootstrapExecPolicy::begin(
        {handoff.generation, *base, reset->stack_top, 0x7fff0, task_token, 0x1200, 0x1300,
            0x1400, 0, 0}, *code, memory);
    if (!policy || !policy->super_state(0x1280a, -0x96, *base)
        || !policy->user_state(0x12818, -0x9c, *base, 0x7ff00)) return out;
    const auto task = policy->find_current_task(0x128be, -0x126, *base, 0);
    if (!task) return out;
    const auto applied = memory.apply({"deuteros-post-timer-find-task-" + std::to_string(handoff.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12868}, W::longword, NativeRuntimeByteOrder::big_endian, 0x128a2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12867}, W::byte, NativeRuntimeByteOrder::big_endian, 0x7f},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12866}, W::byte, NativeRuntimeByteOrder::big_endian, 4},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1286d}, W::byte, NativeRuntimeByteOrder::big_endian, 1},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1286e}, W::longword, NativeRuntimeByteOrder::big_endian, *task}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation; out.task = *task; out.port = 0x1285e;
    out.stop_before_address = 0x128ea; out.accepted = true;
    return out;
}

} // namespace eon
