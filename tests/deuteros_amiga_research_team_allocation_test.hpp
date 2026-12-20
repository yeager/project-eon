#pragma once

#include "engine/deuteros_amiga_research_team_allocation_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_team_allocation(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t address, Width width, std::uint32_t value) {
        assert(memory.apply({"research-team-test-" + std::to_string(address), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x19d5a, Width::word, 1); write(0x19d64, Width::word, 1);
    write(0x2e432, Width::byte, 3);
    write(0x19dfc, Width::word, 0); write(0x137f7, Width::byte, 0xe0);
    write(0x197da, Width::longword, 0xffffffffU);
    const auto before = memory.revision();
    assert(!advance_deuteros_research_team_allocation(1, 1, 0x22ec0, memory).accepted);
    assert(memory.revision() == before);
    auto full = memory;
    assert(full.apply({"research-team-full", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x137f7}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
    // The following byte is free, so this still selects the ninth slot.
    const auto ninth = advance_deuteros_research_team_allocation(1, 2, 0x22ec4, full);
    assert(ninth.accepted && ninth.team == 9);
    const auto team = advance_deuteros_research_team_allocation(1, 1, 0x22ec4, memory);
    assert(team.accepted && team.team == 4 && team.stop_before_address == 0x22eca);
    assert(read(memory, 0x137f7, 1) == 0xf0 && read(memory, 0x19dfc, 2) == 4);
    assert(read(memory, 0x197da, 4) == 0);
    const auto allocated = memory.revision();
    assert(!advance_deuteros_research_team_allocation(1, 2, 0x22ec4, memory).accepted);
    assert(memory.revision() == allocated);
}
} // namespace eon::test
