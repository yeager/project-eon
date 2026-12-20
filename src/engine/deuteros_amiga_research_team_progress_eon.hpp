#pragma once

#include "engine/deuteros_amiga_research_team_status_entry_eon.hpp"

namespace eon {

struct DeuterosResearchTeamProgressEon {
    bool accepted = false, original_execution_observed = false, carry = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t fraction = 0, stop_before_address = 0;
};

// $232ee scales the team's rate by its skill shift and the work input.
// $23316 adds the low quotient byte to the fractional progress counter.
[[nodiscard]] inline DeuterosResearchTeamProgressEon advance_deuteros_research_team_progress(
    const DeuterosResearchTeamStatusEntryEon& entry, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamProgressEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!entry.accepted || entry.original_execution_observed || !entry.generation || !entry.pulse
        || entry.stop_before_address != 0x232ee || !entry.team_word || entry.team_word > 170
        || entry.destination_base != 0x19d84 || read(memory, 0x19dc6, 2) != entry.team_word
        || read(memory, 0x232de, 1) != 0
        || !matches(memory, 0x232ee, 0x30, "712548909955f4a28b802df7606671b9ef670d137bb41ad093c6b2c4aa0d1c41"))
        return reject("Deuteros Research team progress lacks its owned caller or source");
    const auto record = 0x197c2U + (entry.team_word - 1U) * 8U;
    const auto kind = read(memory, record, 1), rate = read(memory, record + 2U, 1);
    const auto effort = read(memory, 0x19dca, 1), fraction = read(memory, 0x19dcb, 1);
    if (!kind || !rate || !effort || !fraction)
        return reject("Deuteros Research team progress inputs are unowned");
    const auto scaled = ((*rate << (*kind & 7U)) & 0xffffU) * *effort;
    const auto sum = *fraction + ((scaled / 0x321U) & 0xffU);
    const auto applied = memory.apply({"deuteros-research-team-progress-" + std::to_string(entry.generation)
        + "-" + std::to_string(entry.pulse), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dcb}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, sum & 0xffU}}});
    if (!applied.accepted) return reject(applied.error);
    result.generation = entry.generation; result.pulse = entry.pulse; result.fraction = sum & 0xffU;
    result.carry = sum > 255U; result.stop_before_address = result.carry ? 0x2331eU : 0x23602U;
    result.accepted = true;
    return result;
}

} // namespace eon
