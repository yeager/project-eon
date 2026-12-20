#pragma once

#include "engine/deuteros_amiga_research_team_progress_eon.hpp"

namespace eon {

struct DeuterosResearchTeamProgressCarryEon {
    bool accepted = false, original_execution_observed = false, level_complete = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t progress = 0, stop_before_address = 0;
};

// $2331e increments the progress byte after a fractional carry.
// $23330 handles the next stage when the increment reaches four.
[[nodiscard]] inline DeuterosResearchTeamProgressCarryEon advance_deuteros_research_team_progress_carry(
    const DeuterosResearchTeamProgressEon& fraction, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamProgressCarryEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dc6, 2), progress = read(memory, 0x19dc8, 1);
    if (!fraction.accepted || fraction.original_execution_observed || !fraction.carry
        || !fraction.generation || !fraction.pulse || fraction.stop_before_address != 0x2331e
        || !team || !*team || *team > 170 || !progress || read(memory, 0x19dcb, 1) != fraction.fraction
        || read(memory, 0x232de, 1) != 0
        || !matches(memory, 0x2331e, 0x12, "79688b22312040f52e0c8be955742a3cc433f04672fc7f295891114b470054ed"))
        return reject("Deuteros Research team carry lacks its owned caller or source");
    const auto advanced = (*progress + 1U) & 0xffU;
    const bool complete = advanced >= 4U;
    if (!complete) {
        const auto applied = memory.apply({"deuteros-research-team-carry-" + std::to_string(fraction.generation)
            + "-" + std::to_string(fraction.pulse), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc8}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, advanced}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = fraction.generation; result.pulse = fraction.pulse; result.progress = advanced;
    result.level_complete = complete; result.stop_before_address = complete ? 0x23330U : 0x23602U;
    result.accepted = true;
    return result;
}

} // namespace eon
