#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_profile_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapLoadRequestEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, destination = 0, length = 0, disk_offset = 0, stop_before_address = 0;
};

// Follow only the two fixed load bodies. No device return or disk copy is
// inferred. ADF $2ea8/4 SHA-256 c9d0e92ee98fb764565435cf198394bf161f873c9f0f9ed18725cf011ade55c7.
// ADF $2f1c/20 SHA-256 128d404ce57817dd66ea31616ad7238a517f3d6e70a8e8ced6a608ec6489d065.
// ADF $2f30/20 SHA-256 2adb53870cf76cae710f2c0fcd421d7ded86b52ee5fcbfbe2a946407558af7a4.
[[nodiscard]] inline DeuterosPostTimerBootstrapLoadRequestEon
prepare_deuteros_post_timer_bootstrap_load(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapProfileEon& profile, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapLoadRequestEon out;
    const auto request = read(memory, 0x12822, 4);
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !profile.accepted
        || profile.original_execution_observed || profile.generation != handoff.generation
        || profile.stop_before_address != 0x12aa8 || profile.return_address != 0x12aaa
        || (profile.target != 0x12b1c && profile.target != 0x12b30 && profile.target != 0x12b44)
        || read(memory, profile.table_address, 4) != profile.target || !request || *request != 0x12826
        || !matches(memory, 0x12aa8, 4, "c9d0e92ee98fb764565435cf198394bf161f873c9f0f9ed18725cf011ade55c7")
        || !matches(memory, 0x12b1c, 20, "128d404ce57817dd66ea31616ad7238a517f3d6e70a8e8ced6a608ec6489d065")
        || !matches(memory, 0x12b30, 20, "2adb53870cf76cae710f2c0fcd421d7ded86b52ee5fcbfbe2a946407558af7a4")) {
        out.error = "Bootstrap load lacks its owned profile or source"; return out;
    }
    const bool title = profile.target == 0x12b30;
    const std::uint32_t destination = title ? 0x13000 : 0x20000;
    const std::uint32_t length = title ? 0x6ca00 : 0x4200;
    const std::uint32_t disk_offset = title ? 0x6e000 : 0x5800;
    const auto applied = memory.apply({"deuteros-post-timer-bootstrap-load-"
        + std::to_string(handoff.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 28}, W::word, NativeRuntimeByteOrder::big_endian, 0x8002},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 36}, W::longword, NativeRuntimeByteOrder::big_endian, length},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 40}, W::longword, NativeRuntimeByteOrder::big_endian, destination},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 44}, W::longword, NativeRuntimeByteOrder::big_endian, disk_offset},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, *request + 30}, W::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation; out.request = *request; out.destination = destination;
    out.length = length; out.disk_offset = disk_offset; out.stop_before_address = 0x12ad2;
    out.accepted = true;
    return out;
}

} // namespace eon
