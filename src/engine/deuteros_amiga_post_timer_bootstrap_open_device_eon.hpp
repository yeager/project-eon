#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_add_port_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapOpenDeviceEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t device = 0, unit = 0, stop_before_address = 0;
};

// Model only Eon's admitted virtual trackdisk binding and the successful
// caller return. The dispatcher has its own subsequent boundary.
// ADF $3110, 12 bytes, SHA-256
// 09a16227e493b94819a140a9024a08380eb2fbc62a505b9bea2f90550b26ea21.
// ADF $311c, 22 bytes, SHA-256
// 69d3f719ef4c2c12d228d02c0e3a35ef013d6aa594276b1baba94721b694615f.
// Device/unit tokens $1200/$1300 are Eon resources, not captured values.
[[nodiscard]] inline DeuterosPostTimerBootstrapOpenDeviceEon
advance_deuteros_post_timer_bootstrap_open_device(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapAddPortEon& port, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapOpenDeviceEon out;
    const auto reset = begin_deuteros_post_timer_bootstrap_reset(handoff, memory);
    const auto base = read(memory, 4, 4);
    const auto code = memory.read_linear_range(0x12800, 34);
    if (!reset || !base || !code || !port.accepted || port.generation != handoff.generation
        || port.stop_before_address != 0x12910 || port.request != 0x12826 || port.port != 0x1285e
        || read(memory, 0x12822, 4) != port.request || read(memory, 0x12834, 4) != port.port
        || !matches(memory, 0x12910, 12, "09a16227e493b94819a140a9024a08380eb2fbc62a505b9bea2f90550b26ea21")
        || !matches(memory, 0x1291c, 22, "69d3f719ef4c2c12d228d02c0e3a35ef013d6aa594276b1baba94721b694615f")) {
        out.error = "Bootstrap OpenDevice lacks its owned caller or source"; return out;
    }
    constexpr std::uint32_t device = 0x1200, unit = 0x1300, task = 0x1100;
    auto policy = DeuterosAmigaBootstrapExecPolicy::begin(
        {handoff.generation, *base, reset->stack_top, 0x7fff0, task, device, unit, 0x1400, 0, 0},
        *code, memory);
    auto next = memory;
    if (!policy || !policy->super_state(0x1280a, -0x96, *base)
        || !policy->user_state(0x12818, -0x9c, *base, 0x7ff00)
        || policy->find_current_task(0x128be, -0x126, *base, 0) != task
        || !policy->add_port(0x128ea, -0x162, *base, port.port, next)
        || !policy->open_trackdisk(0x12910, -0x1bc, *base, 0x128a2, 0, port.request, 0, next)) {
        out.error = "Bootstrap virtual trackdisk binding rejected its request"; return out;
    }
    const auto applied = next.apply({"deuteros-post-timer-open-return-" + std::to_string(handoff.generation)
        + "-" + std::to_string(next.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12856}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0xffffffffU},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12844}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    memory = std::move(next);
    out.generation = handoff.generation; out.device = device; out.unit = unit;
    out.stop_before_address = 0x12a6a; out.accepted = true;
    return out;
}

} // namespace eon
