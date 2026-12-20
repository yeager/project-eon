#pragma once

#include "engine/deuteros_amiga_turn_research_gate_eon.hpp"

namespace eon {

struct DeuterosTurnResearchTeamEntryEon {
    bool accepted = false, original_execution_observed = false, team_present = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0, team_base = 0, destination_base = 0;
};

// $23cf2 calls $235e2 before Research progress. The team path selects
// mode zero at $232de and stops before $232e0. The empty path enters
// the ship-status pass at $23602.
[[nodiscard]] inline DeuterosTurnResearchTeamEntryEon advance_deuteros_turn_research_team_entry(
    const DeuterosTurnResearchGateEon& gate, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnResearchTeamEntryEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dc9, 1);
    if (!gate.accepted || gate.original_execution_observed || gate.interrupted
        || !gate.generation || !gate.pulse || gate.stop_before_address != 0x23cf2 || !team
        || !matches(memory, 0x23cf2, 8, "fbc436eb5d55761c1e328b76158ec897892f3043c787af7f213b0802521057d7")
        || !matches(memory, 0x235e2, 0x20, "d800ff26168520f9324233e7d3f8be074f4488b32c46bd30f00e43d1b21478a7"))
        return reject("Deuteros turn team entry lacks its owned caller or source");
    if (*team) {
        const auto applied = memory.apply({"deuteros-turn-team-entry-" + std::to_string(gate.generation)
            + "-" + std::to_string(gate.pulse), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x232de},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
        result.team_present = true; result.team_base = 0x19dc6; result.destination_base = 0x19d84;
        result.stop_before_address = 0x235fe;
    } else result.stop_before_address = 0x23602;
    result.generation = gate.generation; result.pulse = gate.pulse; result.accepted = true;
    return result;
}

} // namespace eon
