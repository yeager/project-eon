#pragma once

#include "engine/deuteros_amiga_research_team_completion_packed_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_completion_packed(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            Width::byte, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned stage : {0x1cU, 0x1dU}) {
        auto memory = original;
        const auto address = 0x19decU + stage / 2U;
        set(memory, "packed-progress", 0x19dc8, 0);
        set(memory, "packed-fraction", 0x19dcb, 0);
        set(memory, "packed-stage", 0x19dc9, stage + 1U);
        set(memory, "packed-byte", address, 0xab);
        DeuterosResearchTeamCompletionEon completion;
        completion.accepted = true; completion.generation = 1; completion.pulse = 2;
        completion.stage = stage; completion.stop_before_address = 0x2340e;
        auto corrupt = memory;
        set(corrupt, "packed-corrupt", 0x24e26, *read(corrupt, 0x24e26, 1) ^ 1U);
        const auto revision = corrupt.revision();
        assert(!advance_deuteros_research_team_packed_completion(completion, corrupt).accepted
            && corrupt.revision() == revision);
        const auto result = advance_deuteros_research_team_packed_completion(completion, memory);
        const auto expected = stage & 1U ? 0xa0U : 0x0bU;
        assert(result.accepted && result.stop_before_address == 0x24e5a && result.packed_address == address
            && read(memory, address, 1) == expected && read(memory, 0x19dc9, 1) == 0);
    }
}
} // namespace eon::test
