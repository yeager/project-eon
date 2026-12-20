#pragma once

#include "engine/deuteros_amiga_turn_next_status_expiry_eon.hpp"

namespace eon {

struct DeuterosTurnNextStatusEmptyDispatchEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, dispatch_index = 0, stop_before_address = 0;
};

// Admit only a table entry that resolves to the local RTS at $23838.
// Other entries require their own source-bound service.
[[nodiscard]] inline DeuterosTurnNextStatusEmptyDispatchEon advance_deuteros_turn_next_status_empty_dispatch(
    const DeuterosTurnNextStatusExpiryEon& expiry, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnNextStatusEmptyDispatchEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!expiry.accepted || expiry.original_execution_observed || expiry.index >= 98
        || expiry.stop_before_address != 0x238ca || expiry.timer != 0
        || !matches(memory, 0x238ca, 0x16, "c7126cd6ab2411617eabd6c599d4f91cf93ab8ef06a83c43df23d583302dda5f")
        || !matches(memory, 0x2383a, 0x14, "eafc215cef9526150f55f1f07dce14156ece85c2484be595eeb1f03e5df3e49c")
        || !matches(memory, 0x23838, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"))
        return reject("Deuteros status dispatch lacks owned caller or source");
    const auto at = 0x1a376U + expiry.index * 0x18U;
    const auto kind = read(memory, at + 3U, 1), value = read(memory, at + 6U, 1);
    const auto timer = read(memory, at + 8U, 2), selector = read(memory, at + 14U, 1);
    if (!kind || !*kind || value != 0 || timer != 0 || !selector)
        return reject("Deuteros status dispatch record is unowned or changed");
    const auto index = *selector & 0x7fU;
    // The local table ends at $23838, after 24 longwords.
    if (index >= 24 || read(memory, 0x237d8U + index * 4U, 4) != 0x23838)
        return reject("Deuteros status dispatch requires a separate service");
    result.index = expiry.index; result.dispatch_index = index;
    // $238d4 restores D7 before the caller advances A0 at $238d6.
    result.stop_before_address = 0x238d6;
    result.accepted = true;
    return result;
}

} // namespace eon
