#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_counter_eon.hpp"

namespace eon {

// $35c5c preserves the caller registers. A nonzero byte at
// $1c384+group bypasses the random selection and sets $1c2d7.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_group_reset(
    const DeuterosPostShipGroupEon& counter, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipGroupEon out;
    if (!counter.accepted || counter.stop_before_address != 0x35c5c || counter.group >= 9
        || !counter.active_bit_was_set || counter.counter_address != 0x196faU + counter.group
        || read(memory, counter.counter_address, 1) != 0
        || !matches(memory, 0x35c5c, 0x62, "b3df2413d7c2bd67e058f0b31a8bafcfa1d00272b521a5e46563db60804d3f7e")) {
        out.error = "Post-ship group reset lacks its owned caller or source";
        return out;
    }
    const auto flag = read(memory, 0x1c384U + counter.group, 1);
    if (!flag || !*flag) {
        out.error = "Post-ship group reset requires random selection";
        return out;
    }
    const auto applied = memory.apply({"deuteros-post-ship-group-reset-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c2d7}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 1}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = counter; out.stop_before_address = 0x36078;
    return out;
}

} // namespace eon
