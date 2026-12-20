#pragma once

#include "engine/deuteros_amiga_research_team_progress_carry_eon.hpp"
#include <cassert>
#include <tuple>

namespace eon::test {
inline void check_deuteros_research_team_progress_carry(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    DeuterosTurnResearchGateEon gate;
    gate.accepted = true; gate.generation = 1; gate.pulse = 2; gate.stop_before_address = 0x23cf2;
    set(memory, "carry-present", 0x19dc9, Width::byte, 1);
    set(memory, "carry-team", 0x19dc6, Width::word, 1);
    set(memory, "carry-kind", 0x197c2, Width::byte, 1);
    set(memory, "carry-rate", 0x197c4, Width::byte, 200);
    set(memory, "carry-effort", 0x19dca, Width::byte, 255);
    set(memory, "carry-fraction", 0x19dcb, Width::byte, 200);
    const auto team = advance_deuteros_turn_research_team_entry(gate, memory);
    if (!team.accepted) throw std::runtime_error(team.error);
    const auto entry = advance_deuteros_research_team_status_entry(team, memory);
    const auto fraction = advance_deuteros_research_team_progress(entry, memory);
    if (!fraction.accepted || !fraction.carry) throw std::runtime_error("team carry missing");
    for (const auto& [before, after, stop] : {std::tuple{0U, 1U, 0x23602U},
            std::tuple{2U, 3U, 0x23602U}, std::tuple{3U, 4U, 0x23330U}, std::tuple{255U, 0U, 0x23602U}}) {
        auto next = memory;
        set(next, "carry-progress", 0x19dc8, Width::byte, before);
        const auto result = advance_deuteros_research_team_progress_carry(fraction, next);
        assert(result.accepted && result.progress == after && result.stop_before_address == stop
            && read(next, 0x19dc8, 1) == (stop == 0x23330 ? before : after));
    }
    auto corrupt = memory;
    set(corrupt, "carry-corrupt", 0x2331e, Width::byte, *read(corrupt, 0x2331e, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_team_progress_carry(fraction, corrupt).accepted
        && corrupt.revision() == revision);
}
} // namespace eon::test
