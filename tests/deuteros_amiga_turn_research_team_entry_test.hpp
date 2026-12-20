#pragma once

#include "engine/deuteros_amiga_turn_research_team_entry_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_research_team_entry(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            Width::byte, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    DeuterosTurnResearchGateEon gate;
    gate.accepted = true; gate.generation = 1; gate.pulse = 2; gate.stop_before_address = 0x23cf2;
    set(memory, "team-entry-empty", 0x19dc9, 0);
    set(memory, "team-entry-mode", 0x232de, 1);
    const auto revision = memory.revision();
    const auto empty = advance_deuteros_turn_research_team_entry(gate, memory);
    assert(empty.accepted && !empty.team_present && empty.stop_before_address == 0x23602
        && read(memory, 0x232de, 1) == 1 && memory.revision() == revision);
    set(memory, "team-entry-present", 0x19dc9, 4);
    auto corrupt = memory;
    set(corrupt, "team-entry-corrupt", 0x235e2, *read(corrupt, 0x235e2, 1) ^ 1U);
    const auto corrupt_revision = corrupt.revision();
    assert(!advance_deuteros_turn_research_team_entry(gate, corrupt).accepted
        && corrupt.revision() == corrupt_revision);
    const auto team = advance_deuteros_turn_research_team_entry(gate, memory);
    if (!team.accepted) throw std::runtime_error(team.error);
    assert(team.team_present && team.team_base == 0x19dc6 && team.destination_base == 0x19d84
        && team.stop_before_address == 0x235fe && read(memory, 0x232de, 1) == 0);
    gate.interrupted = true;
    assert(!advance_deuteros_turn_research_team_entry(gate, memory).accepted);
}
} // namespace eon::test
