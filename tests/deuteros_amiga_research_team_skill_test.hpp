#pragma once

#include "engine/deuteros_amiga_research_team_skill_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_skill(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "skill-team", 0x19dc6, Width::word, 1);
    set(memory, "skill-mode", 0x232de, Width::byte, 0);
    set(memory, "skill-countdown", 0x197c5, Width::byte, 1);
    set(memory, "skill-name", 0x197c3, Width::byte, 7);
    DeuterosResearchTeamSkillReturnEon entry;
    entry.accepted = true; entry.generation = 1; entry.pulse = 2;
    entry.team_address = 0x197c2; entry.stop_before_address = 0x22e26;
    auto display = memory;
    set(display, "skill-kind-display", 0x197c2, Width::byte, 1);
    const auto category = read(display, 0x22def, 1);
    const auto first = advance_deuteros_research_team_skill(entry, display);
    assert(first.accepted && first.stop_before_address == 0x22e7c && read(display, 0x197c2, 1) == 2
        && read(display, 0x197c5, 1) == category && read(display, 0x39396, 2) == 1
        && read(display, 0x3939c, 2) == 0xa2 && read(display, 0x3939a, 2) == 7);
    auto alternate = memory;
    set(alternate, "skill-kind-alternate", 0x197c2, Width::byte, 0x41);
    const auto second = advance_deuteros_research_team_skill(entry, alternate);
    assert(second.accepted && second.stop_before_address == 0x23602 && read(alternate, 0x197c2, 1) == 0x42);
    auto capped = memory;
    set(capped, "skill-kind-capped", 0x197c2, Width::byte, 3);
    const auto revision = capped.revision();
    const auto third = advance_deuteros_research_team_skill(entry, capped);
    assert(third.accepted && third.stop_before_address == 0x23602 && capped.revision() == revision);
    auto corrupt = memory;
    set(corrupt, "skill-corrupt", 0x22e26, Width::byte, *read(corrupt, 0x22e26, 1) ^ 1U);
    assert(!advance_deuteros_research_team_skill(entry, corrupt).accepted);
}
} // namespace eon::test
