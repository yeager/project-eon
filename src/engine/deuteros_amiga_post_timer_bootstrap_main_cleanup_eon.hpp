#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_load_return_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapMainCleanupEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, exec_base = 0, stop_before_address = 0;
    std::int16_t vector = 0;
};

// $12aee closes the device, then $12afc removes its port. These are
// Eon's virtual resource retirements. The next Exec call is still pending.
// ADF $2eee/14 SHA-256 03f59c7cd86e3ae8cdf1aa49c41fd195eb4089e06ee57e7737064602903cd808.
// ADF $2efc/14 SHA-256 1846a9f2da140793f68dcb0b548c6bc50638659aa1f289f48c1029d90cb29444.
[[nodiscard]] inline DeuterosPostTimerBootstrapMainCleanupEon
advance_deuteros_post_timer_bootstrap_main_cleanup(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapLoadReturnEon& loaded, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerBootstrapMainCleanupEon out;
    const auto base = read(memory, 4, 4);
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !loaded.accepted
        || loaded.original_execution_observed || loaded.generation != handoff.generation
        || loaded.stop_before_address != 0x12aee || loaded.destination != 0x20000 || loaded.length != 0x4200
        || !base || !*base || read(memory, 0x12822, 4) != 0x12826
        || read(memory, 0x12842, 2) != 9 || read(memory, 0x1284a, 4) != 0
        || read(memory, 0x1283a, 4) != 0x1200 || read(memory, 0x1283e, 4) != 0x1300
        || !matches(memory, 0x12aee, 14, "03f59c7cd86e3ae8cdf1aa49c41fd195eb4089e06ee57e7737064602903cd808")) {
        out.error = "Bootstrap main cleanup lacks its owned load or caller"; return out;
    }
    out.generation = handoff.generation; out.request = 0x12826; out.exec_base = *base;
    out.stop_before_address = 0x12afc; out.vector = -0x1c2; out.accepted = true;
    return out;
}

} // namespace eon
