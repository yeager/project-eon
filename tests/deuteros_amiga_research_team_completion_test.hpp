#pragma once

#include "engine/deuteros_amiga_research_team_completion_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_completion(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    DeuterosTurnResearchGateEon gate;
    gate.accepted = true; gate.generation = 1; gate.pulse = 2; gate.stop_before_address = 0x23cf2;
    set(memory, "completion-present", 0x19dc9, Width::byte, 1);
    set(memory, "completion-team", 0x19dc6, Width::word, 1);
    set(memory, "completion-kind", 0x197c2, Width::byte, 1);
    set(memory, "completion-rate", 0x197c4, Width::byte, 200);
    set(memory, "completion-effort", 0x19dca, Width::byte, 255);
    set(memory, "completion-fraction", 0x19dcb, Width::byte, 200);
    const auto team = advance_deuteros_turn_research_team_entry(gate, memory);
    const auto entry = advance_deuteros_research_team_status_entry(team, memory);
    const auto fraction = advance_deuteros_research_team_progress(entry, memory);
    set(memory, "completion-progress", 0x19dc8, Width::byte, 3);
    const auto carry = advance_deuteros_research_team_progress_carry(fraction, memory);
    if (!carry.accepted || !carry.level_complete) throw std::runtime_error("completion carry missing");
    for (unsigned stage : {10U, 0x1cU, 0x1dU, 0x17U}) {
        auto next = memory;
        set(next, "completion-stage", 0x19dc9, Width::byte, stage + 1U);
        set(next, "completion-counter-a", 0x19eb8, Width::word, 0xffff);
        set(next, "completion-counter-b", 0x19eba, Width::word, 7);
        const auto result = advance_deuteros_research_team_completion(carry, next);
        assert(result.accepted && result.stage == stage);
        if (stage == 0x1c || stage == 0x1d) {
            assert(result.stop_before_address == 0x2340e && read(next, 0x19dc8, 1) == 0
                && read(next, 0x19dcb, 1) == 0);
            assert(read(next, stage == 0x1c ? 0x19eb8 : 0x19eba, 2) == (stage == 0x1c ? 0U : 8U));
        } else assert(result.stop_before_address == (stage == 10 ? 0x2333cU : 0x2336cU));
    }
    auto corrupt = memory;
    set(corrupt, "completion-corrupt", 0x23330, Width::byte, *read(corrupt, 0x23330, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_team_completion(carry, corrupt).accepted && corrupt.revision() == revision);
}
} // namespace eon::test
