#pragma once

#include "engine/deuteros_amiga_research_team_completion_packed_eon.hpp"

namespace eon {

struct DeuterosResearchCompletionReturnEon {
    bool accepted = false, original_execution_observed = false, alternate = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0;
};

// $24e5a tail-jumps to $250cc. The non-mode-4 path clears $202c8
// and returns to $23418. Mode 4 enters a separate display service.
[[nodiscard]] inline DeuterosResearchCompletionReturnEon advance_deuteros_research_completion_return(
    const DeuterosResearchTeamPackedCompletionEon& packed, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchCompletionReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto mode = read(memory, 0x22d34, 2);
    if (!packed.accepted || packed.original_execution_observed || !packed.generation || !packed.pulse
        || packed.stop_before_address != 0x24e5a || packed.packed_address != 0x19dfa
        || read(memory, packed.packed_address, 1) != packed.packed_value || read(memory, 0x19dc9, 1) != 0 || !mode
        || !matches(memory, 0x24e5a, 6, "116156b633d2e76c9035058f627fe3dc1ef6bbac98a8e95ef56b834a5c28a43d")
        || !matches(memory, 0x250cc, 0x5c, "3fa9a7a859bd7aba8b3b16d6523434fdbc1597a1fdeeb65ea5ec519892a196e9"))
        return reject("Deuteros Research completion return lacks its owned caller or source");
    if (*mode != 4) {
        const auto applied = memory.apply({"deuteros-research-completion-return-" + std::to_string(packed.generation)
            + "-" + std::to_string(packed.pulse), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = packed.generation; result.pulse = packed.pulse; result.alternate = *mode == 4;
    result.stop_before_address = result.alternate ? 0x250e0U : 0x23418U;
    result.accepted = true;
    return result;
}

} // namespace eon
