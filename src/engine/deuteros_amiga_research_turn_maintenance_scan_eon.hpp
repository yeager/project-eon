#pragma once

#include "engine/deuteros_amiga_research_turn_status_return_eon.hpp"

namespace eon {

struct DeuterosResearchTurnMaintenanceScanEon {
    bool accepted = false, original_execution_observed = false, team_found = false;
    std::string error;
    std::uint32_t index = 0, team_address = 0, dbra_count = 0, stop_before_address = 0;
};

// $23776 clears the maintenance request and scans the team status records.
// Stop before the first qualifying record's timer calculation at $237a4.
[[nodiscard]] inline DeuterosResearchTurnMaintenanceScanEon advance_deuteros_research_turn_maintenance_scan(
    const DeuterosResearchTurnStatusReturnEon& previous, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnMaintenanceScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto pending = read(memory, 0x20292, 1);
    if (!previous.accepted || previous.original_execution_observed || !previous.maintenance_pending
        || previous.stop_before_address != 0x23776 || !pending || !*pending
        || !matches(memory, 0x23776, 0x2e, "2129686edc4dfd9c9c5be7a88cec07e6b234aba743166c8397480c288976af69")
        || !matches(memory, 0x237d6, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"))
        return reject("Deuteros Research maintenance scan lacks its owned caller or source");
    unsigned index = 0;
    for (; index < 170; ++index) {
        const auto kind = read(memory, 0x197c2U + index * 8U, 1);
        if (!kind) return reject("Deuteros Research maintenance team is unowned");
        if (*kind && !(*kind & 0x20U) && (*kind & 7U) && (*kind & 7U) != 7U) break;
    }
    const auto applied = memory.apply({"deuteros-research-turn-maintenance-scan-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20292}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    result.index = index; result.team_found = index < 170;
    result.team_address = 0x197c2U + index * 8U;
    result.dbra_count = result.team_found ? 169U - index : 0xffffU;
    result.stop_before_address = result.team_found ? 0x237a4U : 0x237d6U;
    result.accepted = true;
    return result;
}

} // namespace eon
