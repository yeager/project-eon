#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_expiry_eon.hpp"

namespace eon {

// $38e80 gates the type-eight service using the mapped id's pending byte.
// $1f42c advances the shared seed even when the gate declines dispatch.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_ship_gate(
    const DeuterosPostTimerEon& timer, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    const bool signed_expiry = timer.stop_before_address == 0x38e4a;
    if (!timer.accepted || (!signed_expiry && timer.stop_before_address != 0x38d16) || timer.index >= 9
        || read(memory, 0x38cb8, 2) != timer.index
        || !matches(memory, 0x38e80, 0x24, "0d9dc96fa4f5cae6fe1d5ac962787ea7bac45e1e3047a6225435c16d5f7df12f")
        || !matches(memory, 0x1f42c, 0x26, "0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050"))
        return reject("Post-timer ship gate lacks its owned caller or source");
    const auto at = 0x1c282U + timer.index * 2U;
    const auto value = read(memory, at, 2), mapping = read(memory, 0x1c270U + timer.index * 2U, 2);
    if (!value || (signed_expiry ? (!(*value & 0x8000U) || (*value & 0xffU) != 1) : *value != 1)
        || !mapping || *mapping >= 160)
        return reject("Post-timer ship gate state is unowned");
    const auto id = read(memory, 0x1965aU + *mapping, 1);
    if (!id || !*id || *id > 98 || read(memory, 0x13810U + (*id - 1U) * 0xf6U + 0xeeU, 1) != 8)
        return reject("Post-timer ship gate requires a type-eight ship");
    const auto pending = read(memory, 0x1be90U + *mapping, 1);
    if (!pending) return reject("Post-timer ship gate pending byte is unowned");
    auto next = memory;
    bool dispatch = true;
    if (*pending) {
        const auto seed = read(next, 0x1f42a, 2), clock = read(next, 0x20284, 2);
        if (!seed || !clock) return reject("Post-timer ship gate random state is unowned");
        const auto entry = read(next, 0x20aa6U + (*seed & 0x3ffeU), 2);
        if (!entry) return reject("Post-timer ship gate random table is unowned");
        const auto random = (*entry + *clock) & 0xffffU;
        const auto applied = next.apply({"deuteros-post-ship-gate-random-" + std::to_string(next.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f42a}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, (*seed + random) & 0xffffU}}});
        if (!applied.accepted) { out.error = applied.error; return out; }
        dispatch = (random & 7U) < 4U;
    }
    if (!dispatch) {
        const auto applied = next.apply({"deuteros-post-ship-gate-return-" + std::to_string(next.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) { out.error = applied.error; return out; }
    }
    out.index = timer.index; out.stop_before_address = dispatch ? 0x3601a : 0x38e16; out.accepted = true;
    memory = std::move(next);
    return out;
}

} // namespace eon
