#pragma once

#include "engine/deuteros_amiga_turn_next_status_resume_eon.hpp"

namespace eon {

struct DeuterosTurnSecondaryStatusScanEon {
    bool accepted = false, original_execution_observed = false, record_found = false;
    std::string error;
    std::uint32_t index = 0, record_address = 0, counter = 0, stop_before_address = 0;
};

// $238e0 scans the next 144 status records. It advances A0 by $1c
// without calling a service for an empty record. A populated record
// remains at the separate dispatch boundary.
[[nodiscard]] inline DeuterosTurnSecondaryStatusScanEon advance_deuteros_turn_secondary_status_scan(
    const DeuterosTurnNextStatusScanEon& previous, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnSecondaryStatusScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!previous.accepted || previous.original_execution_observed || previous.record_found
        || previous.index != 98 || previous.stop_before_address != 0x238e0 || !previous.counter
        || read(memory, 0x1bf30, 1) != previous.counter || read(memory, 0x1c37c, 2) != 144
        || !matches(memory, 0x238e0, 0xb0, "f80add3a9f13de03848d27f8d1b185b31372dd2738935b99aa5534edcddaf3f0")
        || !matches(memory, 0x23990, 0x18, "2f3dbf477879113de9b55519483814b5710c986430adf23049d802e7d3ae8107"))
        return reject("Deuteros secondary status scan lacks its owned caller or source");
    std::uint32_t index = 0;
    for (; index < 144; ++index) {
        const auto kind = read(memory, 0x1aca9U + index * 0x1cU, 1);
        if (!kind) return reject("Deuteros secondary status record is unowned");
        if (*kind) break;
    }
    result.index = index; result.record_found = index < 144;
    result.record_address = 0x1aca6U + index * 0x1cU; result.counter = previous.counter;
    result.stop_before_address = result.record_found ? 0x238f6U : 0x23990U;
    result.accepted = true;
    return result;
}

} // namespace eon
