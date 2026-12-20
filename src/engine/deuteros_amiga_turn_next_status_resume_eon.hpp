#pragma once

#include "engine/deuteros_amiga_turn_next_status_empty_dispatch_eon.hpp"

namespace eon {

namespace deuteros_next_status_resume_detail {
[[nodiscard]] inline DeuterosTurnNextStatusScanEon resume(
    std::uint32_t index, std::uint32_t timer, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnNextStatusScanEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (index >= 98 || !matches(memory, 0x23872, 0x10,
            "e7901691ee2a1770f392b6d659fe9335ed474c45b3041783e1a5f10c7b21707a")
        || !matches(memory, 0x238d6, 0xa, "af2e2bcc5480a62ac33794964a88e6f18e08861bbc0962e646deb4320a2ec556")
        || !matches(memory, 0x238e0, 0x20, "204e2823346b9a6ec666de8526081bccd54f49e062b892911b76b8e61cb3dff5"))
        return reject("Deuteros status scan resume lacks its source");
    const auto at = 0x1a376U + index * 0x18U;
    const auto counter = read(memory, 0x1bf30, 1);
    const auto kind = read(memory, at + 3U, 1);
    if (!counter || !*counter || !kind || !*kind || read(memory, at + 8U, 2) != timer)
        return reject("Deuteros status scan resume record is unowned or changed");
    // $238d6 advances A0 by one record and DBRA advances the existing loop.
    // $1bf30 is incremented only at the original entry, never here.
    auto next = index + 1U;
    for (; next < 98; ++next) {
        const auto address = 0x1a376U + next * 0x18U;
        const auto next_kind = read(memory, address + 3U, 1);
        if (!next_kind) return reject("Deuteros resumed status record is unowned");
        if (!*next_kind) continue;
        const auto next_timer = read(memory, address + 8U, 2);
        if (!next_timer) return reject("Deuteros resumed status timer is unowned");
        if (*next_timer) break;
    }
    result.index = next; result.record_found = next < 98;
    result.record_address = 0x1a376U + next * 0x18U;
    result.counter = *counter;
    result.stop_before_address = result.record_found ? 0x23880U : 0x238e0U;
    result.accepted = true;
    return result;
}
} // namespace deuteros_next_status_resume_detail

[[nodiscard]] inline DeuterosTurnNextStatusScanEon resume_deuteros_turn_next_status_scan(
    const DeuterosTurnNextStatusTimerEon& timer, const NativeRuntimeMemory& memory) {
    if (!timer.accepted || timer.original_execution_observed || timer.stop_before_address != 0x238d6
        || !timer.timer) return {};
    return deuteros_next_status_resume_detail::resume(timer.index, timer.timer, memory);
}

[[nodiscard]] inline DeuterosTurnNextStatusScanEon resume_deuteros_turn_next_status_scan(
    const DeuterosTurnNextStatusExpiryEon& expiry, const NativeRuntimeMemory& memory) {
    if (!expiry.accepted || expiry.original_execution_observed || expiry.stop_before_address != 0x238d6)
        return {};
    return deuteros_next_status_resume_detail::resume(expiry.index, expiry.timer, memory);
}

[[nodiscard]] inline DeuterosTurnNextStatusScanEon resume_deuteros_turn_next_status_scan(
    const DeuterosTurnNextStatusEmptyDispatchEon& dispatch, const NativeRuntimeMemory& memory) {
    if (!dispatch.accepted || dispatch.original_execution_observed || dispatch.stop_before_address != 0x238d6)
        return {};
    return deuteros_next_status_resume_detail::resume(dispatch.index, 0, memory);
}

} // namespace eon
