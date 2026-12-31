#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_main_handoff_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainEntryEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t a1 = 0, a6 = 0, a7 = 0, stop_before_address = 0;
    std::uint16_t profile = 0;
};

// The loaded jump reaches $21734. Project its owned stores and stack
// setup up to the first Exec call, without assuming the call returns.
// ADF $6f34/26 SHA-256 9b06703a3597ca61f3aec5a9a54e12afd32eecfb575e6a4c765acc56eb2b995d.
[[nodiscard]] inline DeuterosPostTimerMainEntryEon
enter_deuteros_post_timer_main_stage(const DeuterosPostTimerBootstrapMainHandoffEon& handoff,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainEntryEon out;
    const auto base = read(memory, 4, 4);
    if (!handoff.accepted || handoff.original_execution_observed || !handoff.generation
        || handoff.destination != 0x20000 || handoff.stop_before_address != 0x20000
        || !base || !*base || read(memory, 0x12822, 4) != 0x12826
        || read(memory, 0x12a34, 2) != handoff.profile
        || !matches(memory, 0x20000, 6, "1c3c420f68950a319e336a84f65a55bf597afbfd867ad3e2340dfc428c916e11")
        || !matches(memory, 0x21734, 26, "9b06703a3597ca61f3aec5a9a54e12afd32eecfb575e6a4c765acc56eb2b995d")) {
        out.error = "Main entry lacks its owned bootstrap or source"; return out;
    }
    const auto applied = memory.apply({"deuteros-main-entry-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20976}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x12826},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x21704}, W::word,
            NativeRuntimeByteOrder::big_endian, handoff.profile}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.a1 = 0x12826; out.a6 = *base; out.a7 = 0x22296; out.profile = handoff.profile;
    out.stop_before_address = 0x2174a; out.accepted = true;
    return out;
}

} // namespace eon
