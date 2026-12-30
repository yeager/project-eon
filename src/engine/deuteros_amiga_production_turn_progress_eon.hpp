#pragma once

#include "engine/deuteros_amiga_research_ship_scan_eon.hpp"

namespace eon {

struct DeuterosProductionTurnProgressEon {
    bool accepted = false, original_execution_observed = false, carry = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t progress = 0, fraction = 0, stop_before_address = 0;
};

[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosProductionTurnProgressEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}

// The carry and completion branches share the same $2331e/$23330 code.
[[nodiscard]] inline DeuterosResearchTeamProgressCarryEon advance_deuteros_production_turn_carry(
    const DeuterosProductionTurnProgressEon& progress, NativeRuntimeMemory& memory) {
    if (!progress.accepted || !progress.carry) return {};
    DeuterosResearchTeamProgressEon shared;
    shared.accepted = true; shared.carry = true;
    shared.generation = progress.generation; shared.pulse = progress.pulse;
    shared.fraction = progress.fraction; shared.stop_before_address = 0x2331e;
    return advance_deuteros_research_team_progress_carry(shared, memory);
}

// $235e2 calls $232e0 with A0=$19dc6 and A1=$19d84.
// The common team service advances $19dcb using the rate and $19dca.
// Admit the first three levels; completion has a separate service boundary.
[[nodiscard]] inline DeuterosProductionTurnProgressEon advance_deuteros_production_turn_progress(
    const DeuterosTurnResearchTeamEntryEon& entry, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosProductionTurnProgressEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto team = read(memory, 0x19dc6, 2), project = read(memory, 0x19dc9, 1);
    const auto level = read(memory, 0x19dc8, 1), fraction = read(memory, 0x19dcb, 1);
    const auto effort = read(memory, 0x19dca, 1);
    if (!entry.accepted || entry.original_execution_observed || !entry.generation || !entry.pulse
        || entry.stop_before_address != 0x235fe || entry.team_base != 0x19dc6 || entry.destination_base != 0x19d84
        || !team || !*team || *team > 170 || (*team & 0x8000U) || !project || !*project || *project > 6
        || !level || !*level || *level > 3 || !fraction || !effort
        || read(memory, 0x232de, 1) != 0
        || !matches(memory, 0x235e2, 0x20, "d800ff26168520f9324233e7d3f8be074f4488b32c46bd30f00e43d1b21478a7")
        || !matches(memory, 0x232ee, 0x30, "712548909955f4a28b802df7606671b9ef670d137bb41ad093c6b2c4aa0d1c41")
        || !matches(memory, 0x2331e, 0x12, "79688b22312040f52e0c8be955742a3cc433f04672fc7f295891114b470054ed"))
        return fail("Production turn progress lacks its owned team or source");
    const auto record = 0x197c2U + (*team - 1U) * 8U;
    const auto kind = read(memory, record, 1), rate = read(memory, record + 2U, 1);
    if (!kind || !rate) return fail("Production turn team rate is unowned");
    const auto scaled = ((*rate << (*kind & 7U)) & 0xffffU) * *effort;
    const auto sum = *fraction + ((scaled / 0x321U) & 0xffU);
    const auto advanced = (sum > 255U) ? *level + 1U : *level;
    NativeRuntimeEffectBatch effects{"deuteros-production-turn-progress-" + std::to_string(entry.generation)
        + "-" + std::to_string(entry.pulse), true, {}};
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dcb},
        W::byte, NativeRuntimeByteOrder::big_endian, sum & 0xffU});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = entry.generation; out.pulse = entry.pulse; out.progress = advanced;
    out.fraction = sum & 0xffU; out.carry = sum > 255U;
    out.stop_before_address = out.carry ? 0x2331eU : 0x23602U; out.accepted = true;
    return out;
}

} // namespace eon
