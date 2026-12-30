#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_queue_eon.hpp"
#include "engine/deuteros_amiga_display_prepare_eon.hpp"

namespace eon {

// $36200 calls the shared $393a0 display preparation. The saved
// registers are restored before the queue caller resumes at $36262.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_remove_display(
    const DeuterosPostShipGroupEon& group, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipGroupEon out;
    if (!group.accepted || group.stop_before_address != 0x36200 || !group.id || group.id > 98
        || !matches(memory, 0x36200, 0x0e, "61eaa586d3501673b730ea15fbf0171e1701f3e3844aa5261dda3455c971c246")) {
        out.error = "Post-ship removal display lacks its owned caller or source";
        return out;
    }
    const auto queue = 0x197c2U + (group.id - 1U) * 8U;
    const auto bitmap = read(memory, 0x137f7U + ((group.id - 1U) >> 3U), 1);
    if (read(memory, queue + 7U, 1) != 5 || !bitmap || (*bitmap & (1U << ((group.id - 1U) & 7U)))) {
        out.error = "Post-ship removal display lacks its queue receipt";
        return out;
    }
    auto next = memory;
    if (!prepare_deuteros_amiga_display(next, out.error)) return out;
    out = group;
    out.stop_before_address = 0x36262;
    memory = std::move(next);
    return out;
}

} // namespace eon
