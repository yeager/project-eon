#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_dispatch_eon.hpp"

namespace eon {

struct DeuterosPostShipGroupEon {
    bool accepted = false, active_bit_was_set = false;
    std::string error;
    std::uint32_t index = 0, mapping = 0, id = 0, group = 0, counter_address = 0, stop_before_address = 0;
};

// $3602e uses the low byte of the mapping as an index, then loads
// the ship id. $36044 subtracts group sizes until the first borrow.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_group(
    const DeuterosPostShipDispatchPrefixEon& prefix, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipGroupEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!prefix.accepted || prefix.stop_before_address != 0x3602e || prefix.index >= 9
        || read(memory, 0x38cb8, 2) != prefix.index
        || !matches(memory, 0x3602e, 0x26, "8716eada1e31b7f8bb7d3f332b09a1c24faa6edff211e6f67bcc3abc9a750dc4"))
        return reject("Post-ship group lacks its owned caller or source");
    const auto mapping = read(memory, 0x1c270U + prefix.index * 2U, 2);
    if (!mapping || *mapping >= 160) return reject("Post-ship group mapping is unowned");
    const auto id = read(memory, 0x1965aU + *mapping, 1);
    if (!id) return reject("Post-ship group ship id is unowned");
    out.index = prefix.index; out.mapping = *mapping; out.id = *id;
    out.active_bit_was_set = prefix.active_bit_was_set;
    if (!*id) { out.stop_before_address = 0x36042; out.accepted = true; return out; }
    if (*id != prefix.id) return reject("Post-ship group ship id changed");
    unsigned remainder = *mapping;
    for (unsigned group = 0; group < 9; ++group) {
        const auto size = read(memory, 0x1c3b8U + group, 1);
        if (!size) return reject("Post-ship group size is unowned");
        if (remainder < *size) {
            out.group = group;
            out.counter_address = 0x196faU + group + (prefix.active_bit_was_set ? 0U : 9U);
            if (!read(memory, out.counter_address, 1)) return reject("Post-ship group counter is unowned");
            out.stop_before_address = 0x36064; out.accepted = true;
            return out;
        }
        remainder = (remainder - *size) & 0xffU;
    }
    return reject("Post-ship group search exceeds its owned table");
}

} // namespace eon
