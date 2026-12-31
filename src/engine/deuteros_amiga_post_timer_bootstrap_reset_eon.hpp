#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_handoff_eon.hpp"
#include "engine/deuteros_amiga_bootstrap_dispatch.hpp"

namespace eon {

// Project the resident reset through the first Exec call, without inventing
// an Exec return or treating the old title's stack as a new OS allocation.
[[nodiscard]] inline std::optional<DeuterosAmigaBootstrapReset>
begin_deuteros_post_timer_bootstrap_reset(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!handoff.accepted || handoff.original_execution_observed || !handoff.generation
        || handoff.stop_before_address != 0x12800 || handoff.mode != 4
        || read(memory, 0x12ff8, 4) != handoff.disk_request || handoff.disk_request != 0x205e4
        || read(memory, 0x12ffc, 4) != 4) return std::nullopt;
    const auto code = memory.read_linear_range(0x12800, 34);
    if (!code) return std::nullopt;
    return evaluate_deuteros_amiga_bootstrap_reset(*code, 0x12800, read(memory, 4, 4));
}

} // namespace eon
