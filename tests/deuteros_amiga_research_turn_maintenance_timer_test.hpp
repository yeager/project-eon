#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_timer_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_maintenance_timer(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at,
        Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "maintenance-timer-kind", 0x197c2, Width::byte, 1);
    set(memory, "maintenance-timer-value", 0x197c4, Width::byte, 7);
    set(memory, "maintenance-timer-count", 0x197c6, Width::word, 1);
    set(memory, "maintenance-timer-pending", 0x20292, Width::byte, 0);
    DeuterosResearchTurnMaintenanceScanEon scan;
    scan.accepted = scan.team_found = true; scan.index = 0;
    scan.team_address = 0x197c2; scan.dbra_count = 169; scan.stop_before_address = 0x237a4;
    auto countdown = memory;
    const auto tick = advance_deuteros_research_turn_maintenance_timer(scan, countdown);
    assert(tick.accepted && tick.timer == 0 && tick.value == 7 && tick.stop_before_address == 0x237d0);
    set(countdown, "maintenance-rng-seed", 0x1f42a, Width::word, 0);
    set(countdown, "maintenance-rng-clock", 0x20284, Width::word, 0);
    set(countdown, "maintenance-rng-first", 0x20aa6, Width::word, 3);
    set(countdown, "maintenance-rng-second", 0x20aa8, Width::word, 5);
    auto corrupt = countdown;
    set(corrupt, "maintenance-timer-corrupt", 0x237a4, Width::byte, *read(corrupt, 0x237a4, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_turn_maintenance_timer(scan, corrupt).accepted
        && corrupt.revision() == revision);
    const auto expiry = advance_deuteros_research_turn_maintenance_timer(scan, countdown);
    assert(expiry.accepted && expiry.timer == 5 && expiry.value == 6
        && read(countdown, 0x1f42a, 2) == 8 && read(countdown, 0x197c6, 2) == 5
        && read(countdown, 0x197c4, 1) == 6);
}
} // namespace eon::test
