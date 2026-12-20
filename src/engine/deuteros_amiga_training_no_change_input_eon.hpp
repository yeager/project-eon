#pragma once

#include "engine/deuteros_amiga_training_no_change_mode_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"

namespace eon {

// Resume $1f3e0 after an unchanged Training adjustment. The mode service
// must have taken its unchanged-cache path. Only actual host events release
// a held button; the shared input policy owns the button state.
[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_training_no_change_input(
    const DeuterosAmigaTrainingNoChangeMode& mode, const DeuterosAmigaTrainingNoChangeReturn& returned,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionInputReturnEonResult result;
    if (!mode.accepted || mode.cache_updated || !returned.accepted || returned.original_execution_observed
        || !mode.generation || mode.generation != returned.generation
        || !mode.host_event_count || mode.host_event_count != returned.host_event_count
        || mode.stop_before_address != 0x2239e
        || read(memory, 0x1be88, 4) != mode.value || read(memory, 0x1be8c, 4) != mode.detail
        || read(memory, 0x1be86, 1) != 1
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")) {
        result.error = "Training unchanged input lacks its owned mode return";
        return result;
    }
    return deuteros_training_input_wait_detail::advance(mode.generation, mode.host_event_count,
        waiting, host_event_count, memory);
}

} // namespace eon
