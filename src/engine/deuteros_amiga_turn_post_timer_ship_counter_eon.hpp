#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_group_eon.hpp"

namespace eon {

// $36064 decrements the selected byte. An active-bit removal that
// empties its group calls $35c5c before the remaining mapping updates.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_counter(
    const DeuterosPostShipGroupEon& group, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipGroupEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!group.accepted || group.stop_before_address != 0x36064 || group.index >= 9 || group.group >= 9
        || !group.id || group.id > 98 || read(memory, 0x38cb8, 2) != group.index
        || read(memory, 0x1c270U + group.index * 2U, 2) != group.mapping
        || read(memory, 0x1965aU + group.mapping, 1) != group.id
        || group.counter_address != 0x196faU + group.group + (group.active_bit_was_set ? 0U : 9U)
        || !matches(memory, 0x36054, 0x24, "72f2fe63e3bf8bdb28941d0ca57b09ad81b6ce8586a35cc22af2291d15911802"))
        return reject("Post-ship counter lacks its owned caller or source");
    const auto counter = read(memory, group.counter_address, 1);
    if (!counter) return reject("Post-ship group counter is unowned");
    const auto value = (*counter - 1U) & 0xffU;
    const auto applied = memory.apply({"deuteros-post-ship-counter-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, group.counter_address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = group;
    out.stop_before_address = group.active_bit_was_set && !value ? 0x35c5c : 0x36078;
    return out;
}

} // namespace eon
