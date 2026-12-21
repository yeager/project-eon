#pragma once

#include "engine/deuteros_amiga_research_project_completion_eon.hpp"
#include "engine/deuteros_amiga_research_turn_status_return_eon.hpp"
#include "engine/deuteros_amiga_display_prepare_eon.hpp"

namespace eon {

struct DeuterosResearchProjectSkillEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, turn = 0;
    std::uint32_t technology_address = 0, stop_before_address = 0;
};

// $23756 tail-jumps to $22e12 with the selected technology in a1.
// A return resumes $23cfa. The display call at $22e7c is a separate
// boundary when the advanced skill has no category bits.
[[nodiscard]] inline DeuterosResearchProjectSkillEon
advance_deuteros_research_project_skill(
    const DeuterosResearchProjectCompletionEon& completion, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchProjectSkillEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto technology = read(memory, 0x19dfc, 2);
    const auto project = read(memory, 0x19dff, 1);
    if (!completion.accepted || completion.original_execution_observed
        || !completion.generation || !completion.turn || completion.stop_before_address != 0x22e12
        || !technology || !*technology || *technology > 170
        || !project || !*project || *project > 170
        || completion.project_address != 0x19e54U + (*project - 1U) * 0x28U
        || read(memory, completion.project_address, 1) != *project
        || completion.technology_address != 0x197c2U + (*technology - 1U) * 8U
        || completion.progress < 100 || completion.progress > 110
        || read(memory, completion.project_address + 2U, 1) != completion.progress
        || read(memory, 0x19dfe, 1) != 1
        || !matches(memory, 0x22e12, 0x74, "23df209e1ab98a550b11ee828209b6b73b61fec2ad62830afe529f49c39995c1")
        || !matches(memory, 0x22dee, 16, "aa0a08c180d834553ce9182861e8a26b98e57c60c8d7be7e4832f0b63911f4b8"))
        return reject("Deuteros Research project skill lacks its owned completion or source");
    const auto address = completion.technology_address;
    const auto countdown = read(memory, address + 3U, 1);
    const auto kind = read(memory, address, 1);
    const auto name = read(memory, address + 1U, 1);
    if (!countdown || !kind || !name)
        return reject("Deuteros Research project technology is unowned");

    NativeRuntimeEffectBatch batch{"deuteros-research-project-skill-" + std::to_string(completion.generation)
        + "-" + std::to_string(completion.turn), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    std::uint32_t stop = 0x23cfa;
    if (*countdown > 1) {
        add(address + 3U, Width::byte, *countdown - 1U);
    } else if (*countdown == 1 && (*kind & 7U) < 3U) {
        const auto category = read(memory, 0x22deeU + ((*kind & 0xc0U) >> 4U) + (*kind & 7U), 1);
        if (!category) return reject("Deuteros Research project skill category is unowned");
        const auto advanced = (*kind + 1U) & 0xffU;
        add(address + 3U, Width::byte, *category);
        add(address, Width::byte, advanced);
        add(0x39396, Width::word, 1);
        if (!(advanced & 0xc0U)) {
            add(0x3939c, Width::word, 0xa0U + (advanced & 3U));
            add(0x3939a, Width::word, *name);
            stop = 0x22e7c;
        }
    }
    if (!batch.effects.empty()) {
        const auto applied = memory.apply(batch);
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = completion.generation; result.turn = completion.turn;
    result.technology_address = address; result.stop_before_address = stop;
    result.accepted = true;
    return result;
}

// $22e7c calls the shared display preparation routine, then restores A0
// and returns to the Research turn caller at $23cfa.
[[nodiscard]] inline DeuterosResearchProjectSkillEon
advance_deuteros_research_project_skill_display(
    const DeuterosResearchProjectSkillEon& skill, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchProjectSkillEon result;
    const auto technology = read(memory, 0x19dfc, 2);
    const auto category = read(memory, 0x3939c, 2);
    const auto name = read(memory, skill.technology_address + 1U, 1);
    if (!skill.accepted || skill.original_execution_observed || !skill.generation || !skill.turn
        || skill.stop_before_address != 0x22e7c || !technology || !*technology || *technology > 170
        || skill.technology_address != 0x197c2U + (*technology - 1U) * 8U
        || read(memory, 0x19dfe, 1) != 1 || read(memory, 0x39396, 2) != 1
        || !category || *category < 0xa0 || *category > 0xa3
        || !name || read(memory, 0x3939a, 2) != *name
        || !matches(memory, 0x22e7c, 0xa, "aaac71cc9910c7db7fac904264d1899d99618c0a904139f912cab0a7f335b85e")) {
        result.error = "Deuteros Research project skill display lacks its owned caller or source";
        return result;
    }
    if (!prepare_deuteros_amiga_display(memory, result.error)) return result;
    result = skill;
    result.stop_before_address = 0x23cfa;
    return result;
}

// The ordinary skill return rejoins the same turn maintenance as $2376a.
// The display branch must first finish its separate $22e7c service.
[[nodiscard]] inline DeuterosResearchTurnStatusReturnEon
advance_deuteros_research_project_skill_return(
    const DeuterosResearchProjectSkillEon& skill, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnStatusReturnEon result;
    const auto technology = read(memory, 0x19dfc, 2);
    const auto pending = read(memory, 0x20292, 1);
    if (!skill.accepted || skill.original_execution_observed || !skill.generation || !skill.turn
        || skill.stop_before_address != 0x23cfa || !technology || !*technology || *technology > 170
        || skill.technology_address != 0x197c2U + (*technology - 1U) * 8U
        || read(memory, 0x19dfe, 1) != 1 || !pending
        || !matches(memory, 0x23cfa, 4, "7e932881cfaa9f8f5da1baa7d2a891c7b8924c3df0cf21a95eecbf22480a54ba")
        || !matches(memory, 0x2376c, 0xa, "8c0f8ca166de460ba596edfd060a56f376dd278f9b02bb69e695c4ccfd7687e6")) {
        result.error = "Deuteros Research project skill return lacks its owned caller or source";
        return result;
    }
    result.maintenance_pending = *pending != 0;
    result.stop_before_address = result.maintenance_pending ? 0x23776U : 0x23cfeU;
    result.accepted = true;
    return result;
}

} // namespace eon
