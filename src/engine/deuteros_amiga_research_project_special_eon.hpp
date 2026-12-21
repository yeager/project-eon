#pragma once

#include "engine/deuteros_amiga_research_project_completion_eon.hpp"

namespace eon {

struct DeuterosResearchProjectSpecialEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, message = 0, stop_before_address = 0;
    bool display_pending = false;
    DeuterosResearchProjectCompletionEon completion;
};

// Projects 13 and 25 call separate services at $37760 and $376cc.
// The inactive service returns immediately. The active service initializes
// its bounded project list and stops before the unowned $37dee display call.
[[nodiscard]] inline DeuterosResearchProjectSpecialEon
advance_deuteros_research_project_special(
    std::uint64_t generation, std::uint64_t turn,
    const DeuterosAmigaResearchTurnStatusEon& status, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchProjectSpecialEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto project = read(memory, 0x19dff, 1), technology = read(memory, 0x19dfc, 2);
    if (!generation || !turn || !status.accepted || status.original_execution_observed
        || status.stop_before_address != 0x236e6 || !project || (*project != 13 && *project != 25)
        || !technology || !*technology || *technology > 170
        || status.project_address != 0x19e54U + (*project - 1U) * 0x28U
        || read(memory, status.project_address, 1) != *project
        || read(memory, status.project_address + 2U, 1) != status.progress
        || read(memory, status.project_address + 0x25U, 1) != status.fraction
        || status.progress < 89 || status.progress >= 100
        || !matches(memory, 0x236d8, 0x94, "06e89483381e15b000fa0882a7bb734df864fa012a6cb05aacdec0fdcc573dd5")
        || !matches(memory, 0x22e12, 0x14, "ea19f77134f4ac6bd1b789abc8868b503c094afe24e3b3b0280152ac8b6cc04f")
        || !matches(memory, 0x376cc, 0x4a, "3c6a54b61c7f2ee5359bdedf905b42ce48db6e5fce20d9b8da78388b11d53117")
        || !matches(memory, 0x37760, 0x20, "432b5d12a2ed176cb8c9efc866c96e8a289fe69adf97ffdaa84eb1ca2b8b6f52")
        || !matches(memory, 0x377b0, 0x2e, "3ac346ed80db7910c0fc167f36d6e988675489e06fd34e976e78cd86f0ab7af7")
        || !matches(memory, 0x375ee, 8, "1b482a33b6acf91b445396a36616b0a6afc96d0c7e7cb01fb67cc654ed036aa8")
        || !matches(memory, 0x37608, 6, "ab75c19aa55e59580568513ca93d1028c600272dc6f2ce53c2dc516457fd2cf2"))
        return reject("Deuteros special Research completion lacks its owned status or source");
    const auto progress = status.progress + 11U;
    const auto flag_address = *project == 13 ? 0x1a036U : 0x1a176U;
    // The service reads the flag after $236e8 stores the completed progress.
    // For project 13 the flag is that very progress byte.
    const auto flag = flag_address == status.project_address + 2U
        ? std::optional<std::uint32_t>{progress} : read(memory, flag_address, 1);
    if (!flag) return reject("Deuteros special Research service flag is unowned");
    const bool active = *project == 13 ? *flag != 0 : *flag == 0;
    NativeRuntimeEffectBatch batch{"deuteros-research-special-" + std::to_string(generation)
        + "-" + std::to_string(turn), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(status.project_address + 2U, Width::byte, progress);
    if (active) {
        const auto table = *project == 13 ? 0x37608U : 0x375eeU;
        std::uint32_t slot = 0;
        for (; slot < 3; ++slot) {
            const auto target = read(memory, table + slot * 2U, 2);
            if (!target || *target >= 170) return reject("Deuteros special Research list is unowned");
            if (!*target) break;
            // $377b0 indexes this list directly, without the subtraction at $2365a.
            const auto at = 0x19e54U + *target * 0x28U + 2U;
            const auto current = read(memory, at, 1);
            if (!current) return reject("Deuteros special Research target is unowned");
            if (!*current) add(at, Width::byte, 1);
        }
        const auto message = read(memory, table + (slot + 1U) * 2U, 2);
        if (slot == 3 || !message || !*message)
            return reject("Deuteros special Research message is unowned");
        result.message = *message;
    } else {
        add(0x19dfe, Width::byte, 1);
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.project = *project;
    result.display_pending = active && *project == 25;
    result.stop_before_address = active ? 0x37deeU : 0x22e12U;
    if (!active) {
        result.completion.accepted = true;
        result.completion.generation = generation; result.completion.turn = turn;
        result.completion.project_address = status.project_address;
        result.completion.technology_address = 0x197c2U + (*technology - 1U) * 8U;
        result.completion.stop_before_address = 0x22e12; result.completion.progress = progress;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
