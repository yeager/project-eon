#pragma once

#include "engine/deuteros_amiga_turn_research_team_entry_eon.hpp"

namespace eon {

struct DeuterosResearchTeamStatusEntryEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t team_word = 0, destination_base = 0, stop_before_address = 0;
};

// $232e0 tests the team word after $235fe. Zero returns to $23602;
// a set sign bit selects the alternate $23420 path.
[[nodiscard]] inline DeuterosResearchTeamStatusEntryEon advance_deuteros_research_team_status_entry(
    const DeuterosTurnResearchTeamEntryEon& entry, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamStatusEntryEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dc6, 2);
    if (!entry.accepted || entry.original_execution_observed || !entry.team_present
        || !entry.generation || !entry.pulse || entry.stop_before_address != 0x235fe
        || entry.team_base != 0x19dc6 || entry.destination_base != 0x19d84
        || read(memory, 0x232de, 1) != 0 || !team
        || !matches(memory, 0x235fe, 4, "7ee127fb3326bb8564065f666a6218a3ba142e7c3335c9603e1abe53409b2d10")
        || !matches(memory, 0x232e0, 0xe, "e7869c044a3a3d6dbd739b53ce937f0fdd2dfacce405bb5471c934fa718a73e2"))
        return reject("Deuteros Research team status lacks its owned caller or source");
    result.generation = entry.generation; result.pulse = entry.pulse; result.team_word = *team;
    result.destination_base = entry.destination_base;
    result.stop_before_address = !*team ? 0x23602U : (*team & 0x8000U) ? 0x23420U : 0x232eeU;
    result.accepted = true;
    return result;
}

} // namespace eon
