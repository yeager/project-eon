#pragma once

#include "engine/deuteros_amiga_research_turn_status_eon.hpp"

namespace eon {

struct DeuterosResearchTurnStatusReturnEon {
    bool accepted = false, original_execution_observed = false, maintenance_pending = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// The ordinary Research status branches end with RTS to $23cfa.
// $2376c either returns immediately or enters the pending maintenance pass.
[[nodiscard]] inline DeuterosResearchTurnStatusReturnEon advance_deuteros_research_turn_status_return(
    const DeuterosAmigaResearchTurnStatusEon& status, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnStatusReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const bool path =
        (status.stop_before_address == 0x23660 && status.status == 0)
        || (status.stop_before_address == 0x2367e && status.status == 1)
        || ((status.stop_before_address == 0x2368c || status.stop_before_address == 0x236b0) && status.status == 3)
        || ((status.stop_before_address == 0x236d6 || status.stop_before_address == 0x2376a) && status.status == 2);
    const auto maintenance = read(memory, 0x20292, 1);
    if (!status.accepted || status.original_execution_observed || !path || !maintenance
        || read(memory, 0x19dfe, 1) != status.status
        || !matches(memory, status.stop_before_address, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x23cfa, 4, "7e932881cfaa9f8f5da1baa7d2a891c7b8924c3df0cf21a95eecbf22480a54ba")
        || !matches(memory, 0x2376c, 0xa, "8c0f8ca166de460ba596edfd060a56f376dd278f9b02bb69e695c4ccfd7687e6"))
        return reject("Deuteros Research status return lacks its owned status or source");
    result.maintenance_pending = *maintenance != 0;
    result.stop_before_address = result.maintenance_pending ? 0x23776U : 0x23cfeU;
    result.accepted = true;
    return result;
}

} // namespace eon
