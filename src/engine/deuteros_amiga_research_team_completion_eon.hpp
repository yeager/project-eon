#pragma once

#include "engine/deuteros_amiga_research_team_progress_carry_eon.hpp"

namespace eon {

struct DeuterosResearchTeamCompletionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stage = 0, stop_before_address = 0;
};

// $23330 dispatches the completed stage. Stages $1c/$1d increment
// their respective counters and clear the progress bytes. Other stages
// stop before their distinct continuation or external service.
[[nodiscard]] inline DeuterosResearchTeamCompletionEon advance_deuteros_research_team_completion(
    const DeuterosResearchTeamProgressCarryEon& carry, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamCompletionEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dc6, 2), progress = read(memory, 0x19dc8, 1);
    const auto stage_byte = read(memory, 0x19dc9, 1);
    if (!carry.accepted || carry.original_execution_observed || !carry.level_complete
        || !carry.generation || !carry.pulse || carry.stop_before_address != 0x23330
        || !team || !*team || *team > 170 || !progress || ((*progress + 1U) & 0xffU) != carry.progress
        || !stage_byte || read(memory, 0x232de, 1) != 0
        || !matches(memory, 0x23330, 0x3c, "0cfe31d2d66104dc07ec8690c2bcab58fbafd1648fda382b309113bb85894e6f")
        || !matches(memory, 0x23406, 0xc, "b672ed6f598de20c64c14387f471c1994b63ac70b7b3acc2c91e7b872bc2209f"))
        return reject("Deuteros Research team completion lacks its owned caller or source");
    const auto stage = (*stage_byte - 1U) & 0xffU;
    std::uint32_t stop = stage == 10 ? 0x2333cU : 0x2336cU;
    if (stage == 0x1c || stage == 0x1d) {
        const auto counter_at = 0x19dc6U + (stage == 0x1c ? 0xf2U : 0xf4U);
        const auto counter = read(memory, counter_at, 2);
        if (!counter) return reject("Deuteros Research completion counter is unowned");
        NativeRuntimeEffectBatch batch{"deuteros-research-team-completion-" + std::to_string(carry.generation)
            + "-" + std::to_string(carry.pulse), true, {}};
        const auto add = [&batch](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
            batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
                width, NativeRuntimeByteOrder::big_endian, value});
        };
        add(counter_at, MemoryTransferElementWidth::word, (*counter + 1U) & 0xffffU);
        add(0x19dcb, MemoryTransferElementWidth::byte, 0);
        add(0x19dc8, MemoryTransferElementWidth::byte, 0);
        const auto applied = memory.apply(batch);
        if (!applied.accepted) return reject(applied.error);
        stop = 0x2340e;
    }
    result.generation = carry.generation; result.pulse = carry.pulse;
    result.stage = stage; result.stop_before_address = stop; result.accepted = true;
    return result;
}

} // namespace eon
