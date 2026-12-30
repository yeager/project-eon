#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_timer_init_eon.hpp"

namespace eon {

// $38f7a returns to $38cea, which restores the saved timer index
// and advances it at $38cee. Earlier timers must not be processed twice.
[[nodiscard]] inline DeuterosPostTimerEon resume_deuteros_post_ship_timer_scan(
    const DeuterosPostTimerEon& initialized, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!initialized.accepted || initialized.stop_before_address != 0x38f7a || initialized.index >= 9
        || read(memory, 0x38cb8, 2) != initialized.index
        || !matches(memory, 0x38f7a, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")) {
        out.error = "Post-ship timer scan return lacks its owned index or source";
        return out;
    }
    struct Caller {
        bool accepted = true, original_execution_observed = false;
        std::uint32_t stop_before_address = 0x38cc8;
    };
    return advance_deuteros_post_timer(Caller{}, memory, initialized.index + 1U);
}

} // namespace eon
