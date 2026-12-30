#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_finish_eon.hpp"

namespace eon {

// $36184 restores A0, then $36186 returns from the inline $3601a
// service to the expiry caller at $38eb2. The outer timer index survives.
[[nodiscard]] inline DeuterosPostTimerEon return_deuteros_post_ship_status(
    const DeuterosPostShipGroupEon& finished, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!finished.accepted || finished.stop_before_address != 0x36184 || finished.index >= 9
        || !finished.id || finished.id > 98 || read(memory, 0x38cb8, 2) != finished.index
        || read(memory, 0x1965aU + finished.mapping, 1) != 0
        || read(memory, 0x13810U + (finished.id - 1U) * 0xf6U + 0xeeU, 1) != 0
        || !matches(memory, 0x36184, 4, "7abfb904cbd3af3d8cdf7685cf314e5f92cfb9cd1a9e72899967c7856d866b8f")
        || !matches(memory, 0x38eb2, 0x10, "f385cb1d8936b273a73ab5baf514307527402e77c82208c1a55d842f8eb8edd0")) {
        out.error = "Post-ship status return lacks its owned caller or source";
        return out;
    }
    out.index = finished.index; out.stop_before_address = 0x38eb2; out.accepted = true;
    return out;
}

} // namespace eon
