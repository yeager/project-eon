#pragma once

#include "engine/deuteros_amiga_turn_post_timer_eon.hpp"

namespace eon {

// Both expiry entries clear the timer before consulting the ship mapping.
// Only the branches returning without a ship service are admitted here.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_ship_expiry(
    const DeuterosPostTimerEon& timer, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    const bool signed_expiry = timer.stop_before_address == 0x38e4a;
    if (!timer.accepted || (!signed_expiry && timer.stop_before_address != 0x38d16) || timer.index >= 9
        || read(memory, 0x38cb8, 2) != timer.index
        || !matches(memory, 0x38d16, 0x36, "a1c745aa211f980d7d7fd66f8474d37e8ad7dca02aa0969017f236539fcaa72f")
        || !matches(memory, 0x38e4a, 0x24, "8aaf2ec906aa62a100a8425816173494fe5a52080c0ea4f989359ca8bd1fc4e8"))
        return reject("Post-timer ship expiry lacks its owned caller or source");
    const auto at = 0x1c282U + timer.index * 2U;
    const auto value = read(memory, at, 2), mapping = read(memory, 0x1c270U + timer.index * 2U, 2);
    if (!value || (signed_expiry ? (!(*value & 0x8000U) || (*value & 0xffU) != 1) : *value != 1)
        || !mapping || *mapping >= 160)
        return reject("Post-timer ship expiry state is unowned");
    const auto id = read(memory, 0x1965aU + *mapping, 1);
    if (!id || *id > 98) return reject("Post-timer ship mapping is unsupported");
    if (*id) {
        const auto type = read(memory, 0x13810U + (*id - 1U) * 0xf6U + 0xeeU, 1);
        if (!type || *type == 8) return reject("Post-timer ship requires its separate expiry service");
    }
    const auto applied = memory.apply({"deuteros-post-ship-expiry-return-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.index = timer.index; out.stop_before_address = 0x38e16; out.accepted = true;
    return out;
}

} // namespace eon
