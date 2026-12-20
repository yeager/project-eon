#pragma once

#include "engine/deuteros_amiga_research_team_skill_return_eon.hpp"

namespace eon {

struct DeuterosResearchTeamSkillEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0;
};

// $22e26 advances a team skill after the countdown reaches one.
// The display call at $22e7c remains a separate continuation.
[[nodiscard]] inline DeuterosResearchTeamSkillEon advance_deuteros_research_team_skill(
    const DeuterosResearchTeamSkillReturnEon& entry, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchTeamSkillEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dc6, 2);
    if (!entry.accepted || entry.original_execution_observed || !entry.generation || !entry.pulse
        || entry.stop_before_address != 0x22e26 || !team || !*team || *team > 170
        || entry.team_address != 0x197c2U + (*team - 1U) * 8U || read(memory, entry.team_address + 3U, 1) != 1
        || read(memory, 0x232de, 1) != 0
        || !matches(memory, 0x22e26, 0x60, "8e6f67fadef256013b914a083fe3bf41d0bfc4f54dff0b4adb37688aa5a030d8")
        || !matches(memory, 0x22dee, 16, "aa0a08c180d834553ce9182861e8a26b98e57c60c8d7be7e4832f0b63911f4b8"))
        return reject("Deuteros Research team skill lacks its owned caller or source");
    const auto kind = read(memory, entry.team_address, 1);
    if (!kind) return reject("Deuteros Research team skill is unowned");
    std::uint32_t stop = 0x23602;
    if ((*kind & 7U) < 3U) {
        const auto category = read(memory, 0x22deeU + ((*kind & 0xc0U) >> 4U) + (*kind & 7U), 1);
        const auto name = read(memory, entry.team_address + 1U, 1);
        if (!category || !name) return reject("Deuteros Research skill category is unowned");
        const auto advanced = (*kind + 1U) & 0xffU;
        NativeRuntimeEffectBatch batch{"deuteros-research-team-skill-" + std::to_string(entry.generation)
            + "-" + std::to_string(entry.pulse), true, {}};
        const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
            batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
                width, NativeRuntimeByteOrder::big_endian, value});
        };
        add(entry.team_address + 3U, Width::byte, *category);
        add(entry.team_address, Width::byte, advanced); add(0x39396, Width::word, 1);
        if (!(advanced & 0xc0U)) {
            add(0x3939c, Width::word, 0xa0U + (advanced & 3U));
            add(0x3939a, Width::word, *name);
            stop = 0x22e7c;
        }
        const auto applied = memory.apply(batch);
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = entry.generation; result.pulse = entry.pulse;
    result.stop_before_address = stop; result.accepted = true;
    return result;
}

} // namespace eon
