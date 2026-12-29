#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $23f7e calls $23ca8 even without a pending turn. The local service
// clears $38cba, tests $20291 and returns with Z set on this path.
[[nodiscard]] inline DeuterosAmigaActionButtonEonResult
begin_deuteros_amiga_time_idle_initial(
    const DeuterosAmigaCallbackActionPlanarEonCheckpoint& planar, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionButtonEonResult result;
    if (read(memory,0x20291,1)!=0 || !matches(memory,0x23ca8,0x12,
            "85bef4d2ac9fa1f2538b49a527806e47b1856c976c99f4d1428f461d2a0fc6a9")) {
        result.error="Deuteros Time idle initial call lacks its clear service flag or source";
        return result;
    }
    // The existing wait prefix applies the same clear, window setup and
    // held-button state in source order. It retains the idle scan policy.
    return begin_deuteros_amiga_action_button_wait(planar,memory);
}

} // namespace eon
