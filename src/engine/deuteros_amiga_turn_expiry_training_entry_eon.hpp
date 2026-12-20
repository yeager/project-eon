#pragma once

#include "engine/deuteros_amiga_turn_expiry_draw_eon.hpp"
#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"

namespace eon {

// After the draw returns to $23cd6, the next call is the first Training
// queue. The countdown has already been consumed at $23cc2.
[[nodiscard]] inline DeuterosActiveTrainingQueueEon advance_deuteros_turn_expiry_training_entry(
    const DeuterosTurnExpiryDrawEon& draw, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosActiveTrainingQueueEon rejected;
    if (!draw.accepted || !draw.eon_copied || draw.original_execution_observed
        || !draw.generation || draw.generation != graphics.generation || !draw.pulse || !draw.caller_event
        || draw.stop_before_address != 0x23cd6 || draw.copied_bytes != 192
        || read(memory, 0x1c397, 1) != 0 || read(memory, 0x20291, 1) != 1
        || !matches(memory, 0x23ca8, 0x52, "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c")) {
        rejected.error = "Deuteros expiry Training entry lacks its owned draw or caller";
        return rejected;
    }
    auto next = memory;
    auto queue = deuteros_active_training_detail::advance(draw.generation, draw.pulse, next);
    if (!queue.accepted)
        queue = deuteros_idle_first_training_detail::advance(draw.generation, draw.pulse, next);
    if (queue.accepted) memory = std::move(next);
    return queue;
}

} // namespace eon
