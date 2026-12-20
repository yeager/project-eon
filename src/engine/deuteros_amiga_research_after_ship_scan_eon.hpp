#pragma once

#include "engine/deuteros_amiga_research_ship_scan_eon.hpp"
#include "engine/deuteros_amiga_research_turn_status_eon.hpp"

namespace eon {

// The empty $23648 scan returns to $23cf6, which calls the local
// Research status calculation at $2364a.
[[nodiscard]] inline DeuterosAmigaResearchTurnStatusEon advance_deuteros_research_after_ship_scan(
    const DeuterosResearchShipScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchTurnStatusEon result;
    if (!scan.accepted || scan.original_execution_observed || scan.ship_found || !scan.generation || !scan.pulse
        || scan.index != 98 || scan.dbra_count != 0xffff || scan.stop_before_address != 0x23648
        || read(memory, 0x232de, 1) != 1
        || !matches(memory, 0x23648, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x23cf6, 4, "cfdab92710b595e6a03b74d7a4aca9a7713e44c2d2ffa7b7da79cd1d6ef52b21")) {
        result.error = "Deuteros Research status lacks its completed ship scan or return source";
        return result;
    }
    return advance_deuteros_amiga_research_turn_status(scan.generation, scan.pulse, memory);
}

} // namespace eon
