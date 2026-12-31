#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_main_cleanup_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapMainHandoffEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t destination = 0, profile = 0, stop_before_address = 0;
};

// $12b0a retires the virtual message port. The caller then restores
// the request pointer and branches to the loaded destination.
// ADF $2f0a/14 SHA-256 683af8fa0b5644e21b0577d2a82b99d33234fc37b13d0d7e1190a56feae216c8.
[[nodiscard]] inline DeuterosPostTimerBootstrapMainHandoffEon
finish_deuteros_post_timer_bootstrap_main_cleanup(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapMainCleanupEon& cleanup, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerBootstrapMainHandoffEon out;
    const auto profile = read(memory, 0x12a34, 2);
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !cleanup.accepted
        || cleanup.original_execution_observed || cleanup.generation != handoff.generation
        || cleanup.stop_before_address != 0x12afc || cleanup.vector != -0x1c2
        || cleanup.request != 0x12826 || read(memory, 4, 4) != cleanup.exec_base
        || read(memory, 0x12822, 4) != cleanup.request || !profile
        || !matches(memory, 0x20000, 6, "1c3c420f68950a319e336a84f65a55bf597afbfd867ad3e2340dfc428c916e11")
        || !matches(memory, 0x12afc, 14, "1846a9f2da140793f68dcb0b548c6bc50638659aa1f289f48c1029d90cb29444")
        || !matches(memory, 0x12b0a, 14, "683af8fa0b5644e21b0577d2a82b99d33234fc37b13d0d7e1190a56feae216c8")) {
        out.error = "Bootstrap main handoff lacks its owned cleanup or caller"; return out;
    }
    out.generation = handoff.generation; out.destination = 0x20000; out.profile = *profile;
    out.stop_before_address = 0x20000; out.accepted = true;
    return out;
}

} // namespace eon
