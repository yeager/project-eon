#pragma once

#include "engine/deuteros_amiga_research_skill_display_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_skill_display(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "display-team", 0x19dc6, Width::word, 1);
    set(memory, "display-mode", 0x232de, Width::byte, 0);
    set(memory, "display-countdown", 0x197c5, Width::byte, 1);
    set(memory, "display-kind", 0x197c2, Width::byte, 1);
    set(memory, "display-name", 0x197c3, Width::byte, 7);
    set(memory, "display-aggregate", 0x1378e, Width::longword, 123456);
    set(memory, "display-sprite", 0x1c2ea, Width::byte, 0x5a);
    set(memory, "display-sprite-tail", 0x1c339, Width::byte, 0x7d);
    DeuterosResearchTeamSkillReturnEon entry;
    entry.accepted = true; entry.generation = 1; entry.pulse = 2;
    entry.team_address = 0x197c2; entry.stop_before_address = 0x22e26;
    const auto skill = advance_deuteros_research_team_skill(entry, memory);
    if (!skill.accepted || skill.stop_before_address != 0x22e7c) throw std::runtime_error("skill display not reached");
    auto corrupt = memory;
    set(corrupt, "display-corrupt", 0x393a0, Width::byte, *read(corrupt, 0x393a0, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_skill_display(skill, corrupt).accepted && corrupt.revision() == revision);
    const auto result = advance_deuteros_research_skill_display(skill, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.stop_before_address == 0x23602 && read(memory, 0x1c332, 2) == 1
        && read(memory, 0x1c334, 2) == 234 && read(memory, 0x1c2e2, 1) == 0x5a
        && read(memory, 0x1c331, 1) == 0x7d
        && read(memory, 0x3939e, 1) == 1);
}
} // namespace eon::test
