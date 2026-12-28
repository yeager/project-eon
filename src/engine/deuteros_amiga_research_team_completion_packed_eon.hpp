#pragma once

#include "engine/deuteros_amiga_research_team_completion_eon.hpp"

namespace eon {

struct DeuterosResearchTeamPackedCompletionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t packed_address = 0, packed_value = 0, stop_before_address = 0;
};

// $2340e calls $24e26 for the $1c/$1d completion paths. The latter
// clears the selected packed nibble and the active stage byte.
[[nodiscard]] inline DeuterosResearchTeamPackedCompletionEon advance_deuteros_research_team_packed_completion(
    const DeuterosResearchTeamCompletionEon& completion, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamPackedCompletionEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!completion.accepted || completion.original_execution_observed || !completion.generation || !completion.pulse
        || completion.stop_before_address != 0x2340e || (completion.stage != 0x1c && completion.stage != 0x1d
            && !(completion.stage == 5 && read(memory, 0x19dc6, 2) == 2)
            && !((completion.stage == 2 || completion.stage == 3)
                && (read(memory, 0x19dc6, 2) == 1 || read(memory, 0x19dc6, 2) == 2)))
        || read(memory, 0x19dc8, 1) != 0 || read(memory, 0x19dcb, 1) != 0
        || read(memory, 0x19dc9, 1) != completion.stage + 1U
        || !matches(memory, 0x2340e, 0xa, "02326d3d12bc9f4ee066e465e029c7f698ceda63f2cfa16bd9c63fe9035ea2ee")
        || !matches(memory, 0x24e26, 0x34, "26c9fcd51965823e63e670e8bf316ec7b1e74bcc000983aacd896893638c1557"))
        return reject("Deuteros packed Research completion lacks its owned caller or source");
    const auto address = 0x19decU + completion.stage / 2U;
    const auto packed = read(memory, address, 1);
    if (!packed) return reject("Deuteros packed Research byte is unowned");
    const auto value = *packed & ((completion.stage & 1U) ? 0xf0U : 0x0fU);
    const auto applied = memory.apply({"deuteros-research-packed-completion-" + std::to_string(completion.generation)
        + "-" + std::to_string(completion.pulse), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, value},
         {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc9}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    result.generation = completion.generation; result.pulse = completion.pulse;
    result.packed_address = address; result.packed_value = value;
    result.stop_before_address = 0x24e5a; result.accepted = true;
    return result;
}

} // namespace eon
