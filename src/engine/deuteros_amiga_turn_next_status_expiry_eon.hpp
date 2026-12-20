#pragma once

#include "engine/deuteros_amiga_turn_next_status_timer_eon.hpp"

namespace eon {

struct DeuterosTurnNextStatusExpiryEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, timer = 0, stop_before_address = 0;
};

// $238aa shifts the timer and updates two status flags. The zero-timer
// branch dispatches through $238ca; leave that service to its own caller.
[[nodiscard]] inline DeuterosTurnNextStatusExpiryEon advance_deuteros_turn_next_status_expiry(
    const DeuterosTurnNextStatusTimerEon& timer, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosTurnNextStatusExpiryEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!timer.accepted || timer.original_execution_observed || timer.index >= 98
        || timer.stop_before_address != 0x238aa || timer.timer > 0xffff
        || !matches(memory, 0x238aa, 0x1c, "1c5c497f23122662cded62b58b92df1b6523661b98336e7de8c3af035f6da1e2")
        || !matches(memory, 0x238c6, 0x1a, "744a9eb4b3e1c4b215c00f75b58c7612de7cfca66f247913e1b5350f49054819"))
        return reject("Deuteros status expiry lacks owned caller or source");
    const auto at = 0x1a376U + timer.index * 0x18U;
    const auto kind = read(memory, at + 3U, 1), value = read(memory, at + 6U, 1);
    const auto flags7 = read(memory, at + 7U, 1), flags15 = read(memory, at + 15U, 1);
    const auto count = read(memory, at + 8U, 2);
    if (!kind || !*kind || value != 0 || !flags7 || !flags15 || count != timer.timer)
        return reject("Deuteros status expiry record is unowned or changed");
    const auto shifted = (*count << 1U) & 0xffffU;
    const auto updated = (*flags15 & ~4U) | ((*flags15 & 4U) ? 2U : 0U);
    NativeRuntimeEffectBatch effects{"deuteros-next-status-expiry-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint32_t address, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(at + 8U, Width::word, shifted);
    put(at + 7U, Width::byte, *flags7 & ~0x40U);
    put(at + 15U, Width::byte, updated);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.index = timer.index; result.timer = shifted;
    result.stop_before_address = timer.timer ? 0x238d6U : 0x238caU;
    result.accepted = true;
    return result;
}

} // namespace eon
