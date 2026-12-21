#pragma once

#include "engine/deuteros_amiga_research_project_skill_eon.hpp"
#include "engine/deuteros_amiga_research_turn_maintenance_scan_eon.hpp"
#include "engine/deuteros_amiga_turn_next_status_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_project_skill(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    constexpr std::uint32_t project = 0x19ef4, technology = 0x197c2;
    set(memory, "skill-project", 0x19dff, Width::byte, 5);
    set(memory, "skill-project-id", project, Width::byte, 5);
    set(memory, "skill-progress", project + 2U, Width::byte, 95);
    set(memory, "skill-required", project + 3U, Width::byte, 1);
    set(memory, "skill-effort", project + 0x24U, Width::word, 0x10fa);
    set(memory, "skill-team", 0x19dfc, Width::word, 1);
    set(memory, "skill-kind", technology, Width::byte, 0xc1);
    set(memory, "skill-rate", technology + 2U, Width::byte, 200);
    const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
    const auto completion = advance_deuteros_research_project_completion(1, 2, status, memory);
    assert(completion.accepted);

    auto idle = memory;
    set(idle, "skill-idle", technology + 3U, Width::byte, 0);
    const auto idle_revision = idle.revision();
    const auto no_change = advance_deuteros_research_project_skill(completion, idle);
    assert(no_change.accepted && no_change.stop_before_address == 0x23cfa && idle.revision() == idle_revision);

    auto countdown = memory;
    set(countdown, "skill-countdown", technology + 3U, Width::byte, 3);
    const auto decremented = advance_deuteros_research_project_skill(completion, countdown);
    assert(decremented.accepted && decremented.stop_before_address == 0x23cfa
        && read(countdown, technology + 3U, 1) == 2 && read(countdown, technology, 1) == 0xc1);

    auto advanced = memory;
    set(advanced, "skill-ready", technology + 3U, Width::byte, 1);
    const auto promoted = advance_deuteros_research_project_skill(completion, advanced);
    assert(promoted.accepted && promoted.stop_before_address == 0x23cfa
        && read(advanced, technology, 1) == 0xc2 && read(advanced, technology + 3U, 1) == 3
        && read(advanced, 0x39396, 2) == 1);
    auto no_maintenance = advanced;
    set(no_maintenance, "skill-no-maintenance", 0x20292, Width::byte, 0);
    const auto normal_return = advance_deuteros_research_project_skill_return(promoted, no_maintenance);
    assert(normal_return.accepted && !normal_return.maintenance_pending
        && normal_return.stop_before_address == 0x23cfe);
    const auto next = advance_deuteros_turn_next_status_scan(normal_return, no_maintenance);
    assert(next.accepted);
    auto maintenance = advanced;
    set(maintenance, "skill-maintenance", 0x20292, Width::byte, 1);
    const auto pending_return = advance_deuteros_research_project_skill_return(promoted, maintenance);
    assert(pending_return.accepted && pending_return.maintenance_pending
        && pending_return.stop_before_address == 0x23776);
    const auto scan = advance_deuteros_research_turn_maintenance_scan(pending_return, maintenance);
    assert(scan.accepted && read(maintenance, 0x20292, 1) == 0);

    auto visible = memory;
    set(visible, "skill-visible-kind", technology, Width::byte, 1);
    set(visible, "skill-visible-name", technology + 1U, Width::byte, 2);
    set(visible, "skill-visible-ready", technology + 3U, Width::byte, 1);
    const auto display = advance_deuteros_research_project_skill(completion, visible);
    assert(display.accepted && display.stop_before_address == 0x22e7c
        && read(visible, technology, 1) == 2 && read(visible, technology + 3U, 1) == 30
        && read(visible, 0x3939c, 2) == 0xa2 && read(visible, 0x3939a, 2) == 2);
    assert(!advance_deuteros_research_project_skill_return(display, visible).accepted);
    const auto displayed = advance_deuteros_research_project_skill_display(display, visible);
    assert(displayed.accepted && displayed.stop_before_address == 0x23cfa && read(visible, 0x3939e, 1) == 1);
    assert(advance_deuteros_research_project_skill_return(displayed, visible).accepted);

    auto capped = memory;
    set(capped, "skill-capped-kind", technology, Width::byte, 0xc3);
    set(capped, "skill-capped-ready", technology + 3U, Width::byte, 1);
    const auto capped_revision = capped.revision();
    const auto maximum = advance_deuteros_research_project_skill(completion, capped);
    assert(maximum.accepted && maximum.stop_before_address == 0x23cfa && capped.revision() == capped_revision);

    auto corrupt = memory;
    set(corrupt, "skill-code-corrupt", 0x22e12, Width::byte, *read(corrupt, 0x22e12, 1) ^ 1U);
    const auto corrupt_revision = corrupt.revision();
    assert(!advance_deuteros_research_project_skill(completion, corrupt).accepted
        && corrupt.revision() == corrupt_revision);
    auto invalid = completion;
    invalid.technology_address += 8U;
    const auto before = memory.revision();
    assert(!advance_deuteros_research_project_skill(invalid, memory).accepted && memory.revision() == before);
}
} // namespace eon::test
