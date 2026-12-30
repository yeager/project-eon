#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_reinitialize_fields_eon.hpp"

namespace eon {

// $38ef0 writes the returned A0 record, then $38efa restores D1/D0
// from the expiry caller's stack. The original timer index is retained.
[[nodiscard]] inline DeuterosPostTimerEon return_deuteros_post_ship_reinitialize(
    const DeuterosPostShipReinitializeEon& fields, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!fields.accepted || fields.stop_before_address != 0x38ef0 || !fields.timer.accepted
        || fields.timer.index >= 9 || !fields.id || fields.id > 98
        || read(memory, 0x38cb8, 2) != fields.timer.index
        || !matches(memory, 0x38ef0, 0x10, "e70ebbd58ce478ccd8add5bc7a7fbf5dfb12912de61cd44795798aa2654e858a")) {
        out.error = "Post-ship reinitialization return lacks its owned caller or source";
        return out;
    }
    const auto ship = 0x13810U + (fields.id - 1U) * 0xf6U;
    const auto applied = memory.apply({"deuteros-post-ship-reinit-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, ship}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 0xffff},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, ship + 0xeeU}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 9}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = fields.timer; out.stop_before_address = 0x38f00;
    return out;
}

// $38efa restores the saved mapping and timer offset. $38f00
// increments the group counter and marks the mapping bit before the
// next timer-specific initialization.
[[nodiscard]] inline DeuterosPostTimerEon resume_deuteros_post_ship_reinitialize(
    const DeuterosPostShipReinitializeEon& fields, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!fields.accepted || fields.stop_before_address != 0x38f00 || !fields.timer.accepted
        || fields.timer.index >= 9 || !fields.id || fields.id > 98 || fields.mapping >= 160
        || read(memory, 0x38cb8, 2) != fields.timer.index
        || !matches(memory, 0x38f00, 0x28, "b6bb718e5d015d23e59b9594671b641d69d9eba42f9e0f2fb35a1da8c5c27cb7")) {
        out.error = "Post-ship outer return lacks its owned caller or source";
        return out;
    }
    const auto at = 0x196faU + fields.timer.index;
    const auto bitmap_at = 0x1970cU + fields.mapping / 8U;
    const auto counter = read(memory, at, 1), bitmap = read(memory, bitmap_at, 1);
    if (!counter || !bitmap) { out.error = "Post-ship outer return state is unowned"; return out; }
    const auto ship = 0x13810U + (fields.id - 1U) * 0xf6U;
    const auto applied = memory.apply({"deuteros-post-ship-reinit-outer-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, (*counter + 1U) & 0xffU},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, bitmap_at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, *bitmap | (1U << (fields.mapping & 7U))},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x21130}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, ship}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = fields.timer; out.stop_before_address = 0x38f28;
    return out;
}

} // namespace eon
