#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_gate_eon.hpp"

namespace eon {

struct DeuterosPostShipDispatchPrefixEon {
    bool accepted = false, active_bit_was_set = false;
    std::string error;
    std::uint32_t index = 0, id = 0, stop_before_address = 0;
};

// $3601a calls $3a02e before testing the active bitmap. Admit only
// $3a02e's immediate return, avoiding its stateful display subcalls.
[[nodiscard]] inline DeuterosPostShipDispatchPrefixEon advance_deuteros_post_ship_dispatch_prefix(
    const DeuterosPostTimerEon& gate, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostShipDispatchPrefixEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!gate.accepted || gate.stop_before_address != 0x3601a || gate.index >= 9
        || read(memory, 0x38cb8, 2) != gate.index
        || !matches(memory, 0x3601a, 0x2a, "bc8ecb6c1e5f42e74fb0f656d2a1760e44ca9eee1a3d5186bbb8ad8bf7d2aea0")
        || !matches(memory, 0x3a02e, 0x6a, "df613e73f8a1163e0f7737e4c24bab2c5652ffe400b66be5a4f4df19f54f5be7")
        || !matches(memory, 0x3642e, 0x18, "7f9a69a41e406f076b88820b08e3a415b5eca4305f893511008600189046948e"))
        return reject("Post-ship dispatch prefix lacks its owned caller or source");
    const auto mapping = read(memory, 0x1c270U + gate.index * 2U, 2);
    if (!mapping || *mapping >= 160) return reject("Post-ship dispatch mapping is unowned");
    const auto id = read(memory, 0x1965aU + *mapping, 1);
    if (!id || !*id || *id > 98 || read(memory, 0x13810U + (*id - 1U) * 0xf6U + 0xeeU, 1) != 8)
        return reject("Post-ship dispatch requires its type-eight ship");
    const auto busy = read(memory, 0x1c372, 1), selection = read(memory, 0x1c374, 2);
    if (!busy || !selection || (*busy && *selection))
        return reject("Post-ship dispatch requires the immediate display return");
    const auto bitmap_at = 0x1970cU + *id / 8U;
    const auto bitmap = read(memory, bitmap_at, 1);
    if (!bitmap) return reject("Post-ship active bitmap is unowned");
    const auto mask = 1U << (*id % 8U);
    if (*bitmap & mask) {
        const auto applied = memory.apply({"deuteros-post-ship-bitmap-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, bitmap_at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, *bitmap & ~mask}}});
        if (!applied.accepted) { out.error = applied.error; return out; }
        out.active_bit_was_set = true;
    }
    out.index = gate.index; out.id = *id; out.stop_before_address = 0x3602e; out.accepted = true;
    return out;
}

} // namespace eon
