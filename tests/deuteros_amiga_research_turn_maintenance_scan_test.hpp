#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_maintenance_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            Width::byte, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "maintenance-pending", 0x20292, 1);
    for (unsigned i = 0; i < 170; ++i)
        set(memory, "maintenance-team-" + std::to_string(i), 0x197c2 + i * 8, 0);
    DeuterosResearchTurnStatusReturnEon previous;
    previous.accepted = previous.maintenance_pending = true; previous.stop_before_address = 0x23776;
    auto empty = memory;
    const auto done = advance_deuteros_research_turn_maintenance_scan(previous, empty);
    assert(done.accepted && !done.team_found && done.index == 170 && done.stop_before_address == 0x237d6
        && read(empty, 0x20292, 1) == 0);
    set(memory, "maintenance-skip-flag", 0x197c2, 0x21);
    set(memory, "maintenance-skip-kind", 0x197ca, 7);
    set(memory, "maintenance-last", 0x197c2 + 169 * 8, 1);
    auto corrupt = memory;
    set(corrupt, "maintenance-corrupt", 0x23776, *read(corrupt, 0x23776, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_turn_maintenance_scan(previous, corrupt).accepted
        && corrupt.revision() == revision && read(corrupt, 0x20292, 1) == 1);
    const auto found = advance_deuteros_research_turn_maintenance_scan(previous, memory);
    assert(found.accepted && found.team_found && found.index == 169 && found.dbra_count == 0
        && found.stop_before_address == 0x237a4 && read(memory, 0x20292, 1) == 0);
}
} // namespace eon::test
