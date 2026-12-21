#pragma once

#include "engine/deuteros_amiga_research_report_localization_eon.hpp"

namespace eon {

struct DeuterosResearchReportReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0;
    bool bypassed = false;
};

// $37e58 clears two cached longs and sets the redraw flag before
// returning. A subsequent, separately owned $23e12 call enters $37e70.
// The non-bypass branch requires graphics and disk services before it can
// show the next prompt. No input or completed report rendering is inferred.
[[nodiscard]] inline DeuterosResearchReportReturnEon
advance_deuteros_research_report_reentry(std::uint64_t generation,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchReportReturnEon result;
    if (!generation || !matches(memory, 0x23e12, 8, "b10af8aadd994058aa122f1a8abc217f3c2670180437a5f71c34585723e95ad0")
        || !matches(memory, 0x37e70, 10, "eeb5b1b4c07a384ee4e0b94991678f2caaee1ebfa89f7b0a60d9b123bde85812")) {
        result.error = "Deuteros Research report reentry lacks the owned caller";
        return result;
    }
    const auto flag = read(memory, 0x1ee16, 1);
    if (!flag) {
        result.error = "Deuteros Research report reentry flag is unowned";
        return result;
    }
    result.generation = generation;
    result.bypassed = *flag != 0;
    result.stop_before_address = result.bypassed ? 0x23e18 : 0x37e7a;
    result.accepted = true;
    return result;
}

} // namespace eon
