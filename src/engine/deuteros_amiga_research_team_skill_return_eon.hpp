#pragma once

#include "engine/deuteros_amiga_research_completion_return_eon.hpp"

namespace eon {

struct DeuterosResearchTeamSkillReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t team_address = 0, stop_before_address = 0;
};

// $23418 passes the team record to $22e12. A countdown of one enters
// the skill service without storing zero; larger values are decremented.
[[nodiscard]] inline DeuterosResearchTeamSkillReturnEon advance_deuteros_research_team_skill_return(
    const DeuterosResearchCompletionReturnEon& completion, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamSkillReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dc6, 2), mode = read(memory, 0x22d34, 2);
    if (!completion.accepted || completion.original_execution_observed || completion.alternate
        || !completion.generation || !completion.pulse || completion.stop_before_address != 0x23418
        || !team || !*team || *team > 170 || read(memory, 0x19dc9, 1) != 0
        || !mode || (*mode == 4 && !completion.production_display_applied)
        || !matches(memory, 0x23418, 8, "da20e31b98b9f8eaaed943265ebf34cb477cdca32549c3c9a0746273b14ff112")
        || !matches(memory, 0x22e12, 0x14, "ea19f77134f4ac6bd1b789abc8868b503c094afe24e3b3b0280152ac8b6cc04f"))
        return reject("Deuteros Research team skill return lacks its owned caller or source");
    const auto address = 0x197c2U + (*team - 1U) * 8U;
    const auto countdown = read(memory, address + 3U, 1);
    if (!countdown) return reject("Deuteros Research team skill countdown is unowned");
    if (*countdown > 1) {
        const auto applied = memory.apply({"deuteros-research-team-skill-return-" + std::to_string(completion.generation)
            + "-" + std::to_string(completion.pulse), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, address + 3U}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, *countdown - 1U}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = completion.generation; result.pulse = completion.pulse; result.team_address = address;
    result.stop_before_address = *countdown == 1 ? 0x22e26U : 0x23602U;
    result.accepted = true;
    return result;
}

} // namespace eon
