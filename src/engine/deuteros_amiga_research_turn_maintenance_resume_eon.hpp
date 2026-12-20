#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_timer_eon.hpp"

namespace eon {

// $237d0 advances A0 by the eight-byte record stride and DBRA continues
// the same scan. Return the next eligible team or the completed scan.
[[nodiscard]] inline DeuterosResearchTurnMaintenanceScanEon
resume_deuteros_research_turn_maintenance_scan(
    const DeuterosResearchTurnMaintenanceTimerEon& timer, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnMaintenanceScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!timer.accepted || timer.original_execution_observed || timer.index >= 170
        || timer.stop_before_address != 0x237d0 || read(memory, 0x20292, 1) != 0
        || read(memory, 0x197c6U + timer.index * 8U, 2) != timer.timer
        || read(memory, 0x197c4U + timer.index * 8U, 1) != timer.value
        || !matches(memory, 0x2378e, 0x16, "96bd9ac063bee721f10245b7450532798eb0f1af2e2908c40fc052b6dfa4f848")
        || !matches(memory, 0x237d0, 8, "c69e33f071c822a42be44357e9b50abbb86348921b0146c7977b9ab17d08c882"))
        return reject("Deuteros Research maintenance resume lacks owned caller or source");
    unsigned index = timer.index + 1U;
    for (; index < 170; ++index) {
        const auto kind = read(memory, 0x197c2U + index * 8U, 1);
        if (!kind) return reject("Deuteros Research maintenance team is unowned");
        if (*kind && !(*kind & 0x20U) && (*kind & 7U) && (*kind & 7U) != 7U) break;
    }
    result.index = index; result.team_found = index < 170;
    result.team_address = 0x197c2U + index * 8U;
    result.dbra_count = result.team_found ? 169U - index : 0xffffU;
    result.stop_before_address = result.team_found ? 0x237a4U : 0x237d6U;
    result.accepted = true;
    return result;
}

} // namespace eon
