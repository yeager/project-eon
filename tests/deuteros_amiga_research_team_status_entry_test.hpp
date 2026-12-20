#pragma once

#include "engine/deuteros_amiga_research_team_status_entry_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_status_entry(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    DeuterosTurnResearchGateEon gate;
    gate.accepted = true; gate.generation = 1; gate.pulse = 2; gate.stop_before_address = 0x23cf2;
    set(memory, "status-entry-present", 0x19dc9, Width::byte, 1);
    const auto entry = advance_deuteros_turn_research_team_entry(gate, memory);
    if (!entry.accepted) throw std::runtime_error(entry.error);
    for (const auto& [word, stop] : {std::pair{0U, 0x23602U}, std::pair{4U, 0x232eeU},
            std::pair{0x8001U, 0x23420U}}) {
        auto next = memory;
        set(next, "status-entry-word", 0x19dc6, Width::word, word);
        const auto revision = next.revision();
        const auto status = advance_deuteros_research_team_status_entry(entry, next);
        assert(status.accepted && status.team_word == word && status.stop_before_address == stop
            && next.revision() == revision);
    }
    auto invalid = memory;
    set(invalid, "status-entry-mode", 0x232de, Width::byte, 1);
    assert(!advance_deuteros_research_team_status_entry(entry, invalid).accepted);
    auto corrupt = memory;
    set(corrupt, "status-entry-corrupt", 0x232e0, Width::byte, *read(corrupt, 0x232e0, 1) ^ 1U);
    assert(!advance_deuteros_research_team_status_entry(entry, corrupt).accepted);
}
} // namespace eon::test
