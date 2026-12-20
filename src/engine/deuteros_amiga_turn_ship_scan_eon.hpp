#pragma once

#include "engine/deuteros_amiga_turn_records_eon.hpp"

namespace eon {

struct DeuterosTurnShipScanEon {
    bool accepted = false, original_execution_observed = false, ship_found = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t index = 0, ship_address = 0, timer_base = 0, destination_base = 0;
    std::uint32_t dbra_count = 0, stop_before_address = 0;
};

namespace deuteros_turn_ship_scan_detail {
// $231e0 scans 98 ship records. Stop at the first $23224 call, retaining
// the caller's register values, or at the $23232 return when none qualify.
[[nodiscard]] inline DeuterosTurnShipScanEon scan(std::uint64_t generation, std::uint64_t pulse,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnShipScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!generation || !pulse
        || !matches(memory, 0x231e0, 0x54, "d6f14c0ab46fdcec875d5484c7d6eaf5f1c16dd92efeaec2b4f258574e9c9228"))
        return reject("Deuteros ship scan lacks its owned source");
    for (unsigned index = 0; index < 98; ++index) {
        const auto ship = 0x13810U + index * 0xf6U;
        const auto state = read(memory, ship + 0xf0U, 1);
        if (!state) return reject("Deuteros ship state is unowned");
        if (*state < 3) continue;
        const auto flags = read(memory, ship + 0xf1U, 1);
        if (!flags) return reject("Deuteros ship flags are unowned");
        if (*flags & 0x80U) continue;
        const auto route = read(memory, ship + 0x36U, 1);
        if (!route) return reject("Deuteros ship destination is unowned");
        result.generation = generation; result.pulse = pulse; result.index = index;
        result.ship_address = ship; result.timer_base = ship + 0x8cU;
        result.destination_base = ship + ((*route & 0x40U) ? 0x36U : 0xacU);
        result.dbra_count = 97U - index; result.stop_before_address = 0x23224;
        result.ship_found = result.accepted = true;
        return result;
    }
    result.generation = generation; result.pulse = pulse; result.index = 98;
    result.ship_address = 0x13810U + 98U * 0xf6U; result.dbra_count = 0xffff;
    result.stop_before_address = 0x23232; result.accepted = true;
    return result;
}
} // namespace deuteros_turn_ship_scan_detail

[[nodiscard]] inline DeuterosTurnShipScanEon advance_deuteros_turn_ship_scan(
    const DeuterosTurnFractionEon& fraction, const NativeRuntimeMemory& memory) {
    if (!fraction.accepted || fraction.original_execution_observed || fraction.carry_flags
        || fraction.stop_before_address != 0x231e0) return {};
    return deuteros_turn_ship_scan_detail::scan(fraction.generation, fraction.pulse, memory);
}

[[nodiscard]] inline DeuterosTurnShipScanEon advance_deuteros_turn_ship_scan(
    const DeuterosTurnRecordsEon& records, const NativeRuntimeMemory& memory) {
    if (!records.accepted || records.original_execution_observed || records.records_processed != 16
        || records.stop_before_address != 0x231e0) return {};
    return deuteros_turn_ship_scan_detail::scan(records.generation, records.pulse, memory);
}

} // namespace eon
