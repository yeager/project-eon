#pragma once

#include "engine/deuteros_amiga_research_turn_status_eon.hpp"

namespace eon {

struct DeuterosResearchProjectCompletionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, turn = 0;
    std::uint32_t project_address = 0, technology_address = 0;
    std::uint32_t stop_before_address = 0, progress = 0;
};

// $236e6 completes a project after the fractional carry. The two
// external-service branches remain boundaries until their callers are owned.
[[nodiscard]] inline DeuterosResearchProjectCompletionEon
advance_deuteros_research_project_completion(
    std::uint64_t generation, std::uint64_t turn,
    const DeuterosAmigaResearchTurnStatusEon& status, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchProjectCompletionEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto project = read(memory, 0x19dff, 1);
    const auto technology = read(memory, 0x19dfc, 2);
    if (!generation || !turn || !status.accepted || status.original_execution_observed
        || status.stop_before_address != 0x236e6 || !project || !*project || *project > 170
        || !technology || !*technology || *technology > 170
        || status.project_address != 0x19e54U + (*project - 1U) * 0x28U
        || read(memory, status.project_address, 1) != *project
        || read(memory, status.project_address + 2U, 1) != status.progress
        || read(memory, status.project_address + 0x25U, 1) != status.fraction
        || status.progress < 89 || status.progress >= 100
        || !matches(memory, 0x236d8, 0x94, "06e89483381e15b000fa0882a7bb734df864fa012a6cb05aacdec0fdcc573dd5")
        || !matches(memory, 0x22e12, 0x14, "ea19f77134f4ac6bd1b789abc8868b503c094afe24e3b3b0280152ac8b6cc04f"))
        return reject("Deuteros Research project completion lacks its owned status or source");
    if (*project == 13 || *project == 25)
        return reject("Deuteros Research project completion requires an external service");

    NativeRuntimeEffectBatch batch{"deuteros-research-project-completion-" + std::to_string(generation)
        + "-" + std::to_string(turn), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto progress = status.progress + 11U;
    add(status.project_address + 2U, Width::byte, progress);
    if (*project == 5 || *project == 15) {
        const auto counter = read(memory, 0x1a354, 2);
        if (!counter) return reject("Deuteros Research completion counter is unowned");
        add(0x1a354, Width::word, (*counter + 1U) & 0xffffU);
    } else if (*project != 23) {
        // The source scans at most 32 words and writes to the first zero.
        // When the table is full, its predecrement writes the final word.
        std::uint32_t slot = 31;
        for (std::uint32_t index = 0; index < 32; ++index) {
            const auto entry = read(memory, 0x19e12U + index * 2U, 2);
            if (!entry) return reject("Deuteros Research completion queue is unowned");
            if (!*entry) { slot = index; break; }
        }
        add(0x19e12U + slot * 2U, Width::word, *project);
    }
    add(0x19dfe, Width::byte, 1);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = generation; result.turn = turn;
    result.project_address = status.project_address;
    result.technology_address = 0x197c2U + (*technology - 1U) * 8U;
    result.stop_before_address = 0x22e12; result.progress = progress;
    result.accepted = true;
    return result;
}

} // namespace eon
