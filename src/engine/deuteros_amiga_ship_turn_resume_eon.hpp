#pragma once

#include "engine/deuteros_amiga_ship_turn_status_eon.hpp"

namespace eon {

// $23228 advances A1 by one ship record, then DBRA decrements D5.
// The next qualifying ship stops at the same $23224 call as the first scan.
[[nodiscard]] inline DeuterosTurnShipScanEon advance_deuteros_ship_turn_resume(
    const DeuterosShipTurnStatusEon& status, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnShipScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!status.accepted || status.original_execution_observed || !status.generation || !status.pulse
        || status.stop_before_address != 0x23228 || status.ship_index >= 98
        || status.dbra_count != 97U - status.ship_index
        || status.next_ship_address != 0x13810U + (status.ship_index + 1U) * 0xf6U
        || !matches(memory, 0x231e0, 0x54, "d6f14c0ab46fdcec875d5484c7d6eaf5f1c16dd92efeaec2b4f258574e9c9228"))
        return reject("Deuteros ship scan resume lacks its owned caller or source");
    for (unsigned index = status.ship_index + 1U; index < 98; ++index) {
        const auto ship = 0x13810U + index * 0xf6U;
        const auto state = read(memory, ship + 0xf0U, 1);
        if (!state) return reject("Deuteros resumed ship state is unowned");
        if (*state < 3) continue;
        const auto flags = read(memory, ship + 0xf1U, 1);
        if (!flags) return reject("Deuteros resumed ship flags are unowned");
        if (*flags & 0x80U) continue;
        const auto route = read(memory, ship + 0x36U, 1);
        if (!route) return reject("Deuteros resumed ship destination is unowned");
        result.generation = status.generation; result.pulse = status.pulse; result.index = index;
        result.ship_address = ship; result.timer_base = ship + 0x8cU;
        result.destination_base = ship + ((*route & 0x40U) ? 0x36U : 0xacU);
        result.dbra_count = 97U - index; result.stop_before_address = 0x23224;
        result.ship_found = result.accepted = true;
        return result;
    }
    result.generation = status.generation; result.pulse = status.pulse; result.index = 98;
    result.ship_address = 0x13810U + 98U * 0xf6U; result.dbra_count = 0xffff;
    result.stop_before_address = 0x23232; result.accepted = true;
    return result;
}

} // namespace eon
