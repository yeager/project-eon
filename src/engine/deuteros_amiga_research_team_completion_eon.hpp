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
// their respective counters and clear the progress bytes. The first
// Orbital Factory Section order uses the local byte counter at $240dc.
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
    if ((stage == 5 && *team == 2) || ((stage == 2 || stage == 3) && (*team == 1 || *team == 2))) {
        const auto counter_address = 0x19da6U + stage;
        const auto counter = read(memory, counter_address, 1);
        if (!counter || *counter >= 0xc8
            || !matches(memory, 0x233ee, 0x20, "f3b8ae389a90e80ec3c5aff4d21f405b646b42a6e5c878318a44b9732d893632")
            || !matches(memory, 0x240dc, 0x7c, "7be24635ebb081fd46ca6d9119fdf2a73e93b7af4c2a6974b14f7bb6e1dc2995")
            || !matches(memory, 0x23406, 0x12, "31a3e1a6f34d3c5cd9df111d4dc5e1c70d6c66bc056e830035d5089385d210b6"))
            return reject("Deuteros Production completion counter or source differs");
        const auto applied = memory.apply({"deuteros-production-unit-completion-"
            + std::to_string(carry.generation) + "-" + std::to_string(carry.pulse), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, counter_address}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, *counter + 1U},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dcb}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, 0},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc8}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
        stop = 0x2340e;
    } else if (stage == 0x1c || stage == 0x1d) {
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
