#pragma once

#include "engine/deuteros_amiga_research_team_skill_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_skill_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "skill-return-team", 0x19dc6, Width::word, 1);
    set(memory, "skill-return-stage", 0x19dc9, Width::byte, 0);
    set(memory, "skill-return-mode", 0x22d34, Width::word, 0);
    DeuterosResearchCompletionReturnEon completion;
    completion.accepted = true; completion.generation = 1; completion.pulse = 2;
    completion.stop_before_address = 0x23418;
    for (unsigned countdown : {0U, 1U, 2U, 255U}) {
        auto next = memory;
        set(next, "skill-return-countdown", 0x197c5, Width::byte, countdown);
        const auto revision = next.revision();
        const auto result = advance_deuteros_research_team_skill_return(completion, next);
        assert(result.accepted && result.team_address == 0x197c2
            && result.stop_before_address == (countdown == 1 ? 0x22e26U : 0x23602U)
            && read(next, 0x197c5, 1) == (countdown > 1 ? countdown - 1 : countdown));
        if (countdown <= 1) assert(next.revision() == revision);
    }
    auto corrupt = memory;
    set(corrupt, "skill-return-corrupt", 0x22e12, Width::byte, *read(corrupt, 0x22e12, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_team_skill_return(completion, corrupt).accepted
        && corrupt.revision() == revision);
}
} // namespace eon::test
