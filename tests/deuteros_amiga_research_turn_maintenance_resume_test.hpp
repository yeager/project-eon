#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_maintenance_resume(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    for (unsigned i = 0; i < 170; ++i)
        set(memory, "resume-team-" + std::to_string(i), 0x197c2 + i * 8, Width::byte, 0);
    set(memory, "resume-first-kind", 0x197c2, Width::byte, 1);
    set(memory, "resume-first-value", 0x197c4, Width::byte, 7);
    set(memory, "resume-first-timer", 0x197c6, Width::word, 1);
    set(memory, "resume-pending", 0x20292, Width::byte, 0);
    DeuterosResearchTurnMaintenanceScanEon scan;
    scan.accepted = scan.team_found = true; scan.index = 0;
    scan.team_address = 0x197c2; scan.dbra_count = 169; scan.stop_before_address = 0x237a4;
    const auto timer = advance_deuteros_research_turn_maintenance_timer(scan, memory);
    if (!timer.accepted) throw std::runtime_error(timer.error);
    auto empty = memory;
    const auto done = resume_deuteros_research_turn_maintenance_scan(timer, empty);
    assert(done.accepted && !done.team_found && done.index == 170 && done.stop_before_address == 0x237d6);
    set(memory, "resume-skipped", 0x197ca, Width::byte, 0x21);
    set(memory, "resume-next", 0x197d2, Width::byte, 3);
    const auto next = resume_deuteros_research_turn_maintenance_scan(timer, memory);
    assert(next.accepted && next.team_found && next.index == 2 && next.dbra_count == 167
        && next.team_address == 0x197d2 && next.stop_before_address == 0x237a4);
    set(memory, "resume-corrupt", 0x237d0, Width::byte, *read(memory, 0x237d0, 1) ^ 1U);
    assert(!resume_deuteros_research_turn_maintenance_scan(timer, memory).accepted);
}
} // namespace eon::test
