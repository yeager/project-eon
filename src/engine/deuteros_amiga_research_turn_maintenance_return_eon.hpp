#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_resume_eon.hpp"

namespace eon {

struct DeuterosResearchTurnMaintenanceReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stack_after = 0, return_address = 0, next_call_target = 0;
};

// The exhausted scan returns to the caller at $23cfe. The return longword
// must already be owned; the following BSR is identified without executing it.
[[nodiscard]] inline DeuterosResearchTurnMaintenanceReturnEon
return_deuteros_research_turn_maintenance_scan(
    const DeuterosResearchTurnMaintenanceScanEon& scan,
    const NativeRuntimeMemory& memory, std::uint32_t stack_address) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnMaintenanceReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || scan.team_found
        || scan.index != 170 || scan.dbra_count != 0xffff || scan.stop_before_address != 0x237d6
        || read(memory, 0x20292, 1) != 0 || (stack_address & 1U) || stack_address > 0xfffffbU
        || !matches(memory, 0x237d6, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x23cfa, 8, "f73e4298152d670c1d66fb50221d20e7e5a6bb635d81dfb3484728415b6ad8c7")
        || !matches(memory, 0x2384e, 0x1a, "08e8237bdec421f55eb9d80ef33d03de4bbf0d9cac5ad377e5520295a22afbbc"))
        return reject("Deuteros Research maintenance return lacks owned caller or source");
    // The Amiga stack is big-endian and may be above the 24-bit address space
    // only when the caller supplied an invalid address.
    const auto high = read(memory, stack_address, 2), low = read(memory, stack_address + 2U, 2);
    if (!high || !low || ((*high << 16U) | *low) != 0x23cfeU)
        return reject("Deuteros Research maintenance return stack is unowned or differs");
    result.stack_after = stack_address + 4U;
    result.return_address = 0x23cfe; result.next_call_target = 0x2384e;
    result.accepted = true;
    return result;
}

} // namespace eon
