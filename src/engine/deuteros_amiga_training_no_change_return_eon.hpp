#pragma once

#include "engine/deuteros_amiga_training_adjustment_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingNoChangeReturn {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, next_target = 0;
    bool original_execution_observed = false;
};

// A rejected adjustment returns to the dispatcher without a redraw. Resolve
// the next call only from its owned live pointer. No input or timer is advanced.
[[nodiscard]] inline DeuterosAmigaTrainingNoChangeReturn
advance_deuteros_amiga_training_no_change_return(
    const DeuterosAmigaTrainingAdjustmentEonResult& adjustment,
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingNoChangeReturn result;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    const auto pointer = read(memory, 0x222a2, 4);
    if (!adjustment.accepted || !adjustment.eon_applied || adjustment.original_execution_observed
        || adjustment.changed || adjustment.stop_before_address != 0x22390
        || !selection.accepted || !selection.eon_applied || !selection.generation
        || adjustment.generation != selection.generation || adjustment.host_event_count <= selection.host_event_count
        || !hit || hit->identity != selection.hit.identity || hit->index != selection.hit.index
        || read(memory, 0x22292, 4) != hit->identity || read(memory, 0x2229e, 2) != hit->index
        || read(memory, 0x19d54, 4) != adjustment.resource_after
        || adjustment.field_index > 1
        || read(memory, 0x19d5aU + 2U * adjustment.field_index, 2) != adjustment.value_after
        || adjustment.resource_before != adjustment.resource_after
        || adjustment.value_before != adjustment.value_after || !pointer
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x242fa, 0xa2, "f91811227d8f7f7e2ece41e32a7f96710ca765e56d85d09b97bb81eb4fef04f9")) {
        result.error = "Training unchanged return lacks owned caller or state";
        return result;
    }
    // $22390 first checks $222be, then calls the mode service if clear.
    const auto gate = read(memory, 0x222be, 1);
    if (!gate) { result.error = "Training dispatcher gate is unowned"; return result; }
    result.generation = adjustment.generation;
    result.host_event_count = adjustment.host_event_count;
    result.stop_before_address = *gate ? 0x223aaU : 0x22398U;
    result.next_target = *gate ? 0U : 0x20aa6U;
    result.accepted = true;
    return result;
}

} // namespace eon
