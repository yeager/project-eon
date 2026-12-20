#pragma once

#include "engine/deuteros_amiga_research_ship_status_tick_eon.hpp"

namespace eon {

// $2363c restores D7, advances A0, and resumes the $23616 scan.
// The selector remains one throughout the scan.
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan_resume(
    const DeuterosResearchShipStatusTickEon& tick, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchShipScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!tick.accepted || tick.original_execution_observed || !tick.generation || !tick.pulse
        || tick.stop_before_address != 0x2363c || tick.ship_index >= 98 || read(memory, 0x232de, 1) != 1
        || !matches(memory, 0x23602, 0x48, "ec6551b3e0e94b6303278121f5fa9d4ba4d6643e622ac7cc8261c71568885858"))
        return reject("Deuteros Research ship scan resume lacks its owned caller or source");
    unsigned index = tick.ship_index + 1U;
    for (; index < 98; ++index) {
        const auto ship = 0x13810U + index * 0xf6U;
        const auto flags = read(memory, ship + 0xf1U, 1);
        if (!flags) return reject("Deuteros resumed Research ship flags are unowned");
        if (*flags & 0x80U) continue;
        const auto word = read(memory, ship, 2), stage = read(memory, ship + 3U, 1);
        if (!word || !stage) return reject("Deuteros resumed Research ship status is unowned");
        if ((*word & 0x8000U) || *stage) break;
    }
    result.generation = tick.generation; result.pulse = tick.pulse; result.index = index;
    result.ship_found = index < 98; result.ship_address = 0x13810U + index * 0xf6U;
    result.dbra_count = result.ship_found ? 97U - index : 0xffffU;
    result.stop_before_address = result.ship_found ? 0x23638U : 0x23648U;
    result.accepted = true;
    return result;
}

} // namespace eon
