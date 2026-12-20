#pragma once

#include "engine/deuteros_amiga_research_team_progress_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_progress(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    DeuterosTurnResearchGateEon gate;
    gate.accepted = true; gate.generation = 1; gate.pulse = 2; gate.stop_before_address = 0x23cf2;
    set(memory, "progress-present", 0x19dc9, Width::byte, 1);
    set(memory, "progress-team", 0x19dc6, Width::word, 1);
    set(memory, "progress-kind", 0x197c2, Width::byte, 1);
    set(memory, "progress-rate", 0x197c4, Width::byte, 200);
    set(memory, "progress-effort", 0x19dca, Width::byte, 255);
    const auto team = advance_deuteros_turn_research_team_entry(gate, memory);
    if (!team.accepted) throw std::runtime_error(team.error);
    const auto entry = advance_deuteros_research_team_status_entry(team, memory);
    if (!entry.accepted) throw std::runtime_error(entry.error);
    auto carry = memory;
    set(carry, "progress-fraction-carry", 0x19dcb, Width::byte, 200);
    const auto advanced = advance_deuteros_research_team_progress(entry, carry);
    assert(advanced.accepted && advanced.carry && advanced.fraction == 71
        && advanced.stop_before_address == 0x2331e && read(carry, 0x19dcb, 1) == 71);
    set(memory, "progress-fraction", 0x19dcb, Width::byte, 0);
    auto invalid = memory;
    set(invalid, "progress-corrupt", 0x232ee, Width::byte, *read(invalid, 0x232ee, 1) ^ 1U);
    const auto revision = invalid.revision();
    assert(!advance_deuteros_research_team_progress(entry, invalid).accepted && invalid.revision() == revision);
    const auto plain = advance_deuteros_research_team_progress(entry, memory);
    assert(plain.accepted && !plain.carry && plain.fraction == 127 && plain.stop_before_address == 0x23602);
}
} // namespace eon::test
