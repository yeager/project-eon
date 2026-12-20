#pragma once

#include "engine/deuteros_amiga_research_ship_scan_resume_eon.hpp"

namespace eon {

struct DeuterosResearchShipStatusScanEon {
    bool accepted = false, original_execution_observed = false, entry_found = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t ship_index = 0, entry_index = 0, entry_value = 0, stop_before_address = 0;
};

// $23502 searches the 32 status bytes, starting at the low five bits of
// the ship's status word. An empty table returns to $2363c. A nonzero
// entry reaches $23522 before any status or record is changed.
[[nodiscard]] inline DeuterosResearchShipStatusScanEon advance_deuteros_research_ship_status_scan(
    const DeuterosResearchShipStatusTickEon& tick, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchShipStatusScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!tick.accepted || tick.original_execution_observed || !tick.generation || !tick.pulse
        || tick.stop_before_address != 0x23502 || tick.ship_index >= 98 || read(memory, 0x232de, 1) != 1
        || !matches(memory, 0x23420, 0x14, "80faf5d4ccebf81a73cd313629f71f021b97e2ca5d77e9b0bf3fdea90814d026")
        || !matches(memory, 0x23502, 0x20, "54b89b4385ad6294f5bbda10eaf413fac5c04f4590189b9b6056fd0119dee265"))
        return reject("Deuteros Research ship status scan lacks its owned caller or source");
    const auto ship = 0x13810U + tick.ship_index * 0xf6U;
    const auto word = read(memory, ship, 2), stage = read(memory, ship + 3U, 1);
    const auto flags = read(memory, ship + 0xf1U, 1);
    if (!word || !(*word & 0x8000U) || stage != 0 || !flags || (*flags & 0x80U))
        return reject("Deuteros Research ship status scan lacks its signed zero-stage record");
    result.generation = tick.generation; result.pulse = tick.pulse; result.ship_index = tick.ship_index;
    for (unsigned n = 0; n < 32; ++n) {
        const auto index = (*word + n) & 31U;
        const auto value = read(memory, ship + 6U + index, 1);
        if (!value) return reject("Deuteros Research ship status byte is unowned");
        if (*value) {
            result.entry_found = true; result.entry_index = index; result.entry_value = *value;
            result.stop_before_address = 0x23522; result.accepted = true;
            return result;
        }
    }
    result.stop_before_address = 0x2363c; result.accepted = true;
    return result;
}

// An empty $23502 table returns through $2363c, just as a non-carry
// fractional tick does. Verify the table is still empty before resuming.
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan_resume(
    const DeuterosResearchShipStatusScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!scan.accepted || scan.original_execution_observed || scan.entry_found
        || !scan.generation || !scan.pulse || scan.ship_index >= 98
        || scan.stop_before_address != 0x2363c || read(memory, 0x232de, 1) != 1)
        return {};
    const auto ship = 0x13810U + scan.ship_index * 0xf6U;
    const auto word = read(memory, ship, 2);
    if (!word || !(*word & 0x8000U) || read(memory, ship + 3U, 1) != 0) return {};
    for (unsigned i = 0; i < 32; ++i)
        if (read(memory, ship + 6U + i, 1) != 0) return {};
    DeuterosResearchShipStatusTickEon returned;
    returned.accepted = true; returned.generation = scan.generation; returned.pulse = scan.pulse;
    returned.ship_index = scan.ship_index; returned.stop_before_address = 0x2363c;
    return advance_deuteros_research_ship_scan_resume(returned, memory);
}

} // namespace eon
