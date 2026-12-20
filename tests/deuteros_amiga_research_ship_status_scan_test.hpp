#pragma once

#include "engine/deuteros_amiga_research_ship_status_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_ship_status_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "scan-mode", 0x232de, Width::byte, 1);
    set(memory, "scan-word", 0x13810, Width::word, 0x801f);
    set(memory, "scan-stage", 0x13813, Width::byte, 0);
    set(memory, "scan-flags", 0x13901, Width::byte, 0);
    for (unsigned i = 0; i < 32; ++i)
        set(memory, "scan-empty-" + std::to_string(i), 0x13816 + i, Width::byte, 0);
    DeuterosResearchShipScanEon ship;
    ship.accepted = ship.ship_found = true; ship.generation = 1; ship.pulse = 2;
    ship.ship_address = 0x13810; ship.dbra_count = 97; ship.stop_before_address = 0x23638;
    const auto tick = advance_deuteros_research_ship_status_tick(ship, memory);
    assert(tick.accepted && tick.stop_before_address == 0x23502);
    const auto revision = memory.revision();
    const auto empty = advance_deuteros_research_ship_status_scan(tick, memory);
    assert(empty.accepted && !empty.entry_found && empty.stop_before_address == 0x2363c
        && memory.revision() == revision);
    set(memory, "scan-next-word", 0x13810 + 0xf6, Width::word, 0x8002);
    set(memory, "scan-next-stage", 0x13810 + 0xf6 + 3, Width::byte, 0);
    set(memory, "scan-next-flags", 0x13810 + 0xf6 + 0xf1, Width::byte, 0);
    const auto resumed = advance_deuteros_research_ship_scan_resume(empty, memory);
    assert(resumed.accepted && resumed.ship_found && resumed.index == 1
        && resumed.stop_before_address == 0x23638);
    set(memory, "scan-wrapped-entry", 0x13816, Width::byte, 2);
    assert(!advance_deuteros_research_ship_scan_resume(empty, memory).accepted);
    const auto found = advance_deuteros_research_ship_status_scan(tick, memory);
    assert(found.accepted && found.entry_found && found.entry_index == 0 && found.entry_value == 2
        && found.stop_before_address == 0x23522);
    auto corrupt = memory;
    set(corrupt, "scan-corrupt", 0x23502, Width::byte, *read(corrupt, 0x23502, 1) ^ 1U);
    assert(!advance_deuteros_research_ship_status_scan(tick, corrupt).accepted);
    set(memory, "scan-wrong-stage", 0x13813, Width::byte, 1);
    assert(!advance_deuteros_research_ship_status_scan(tick, memory).accepted);
}
} // namespace eon::test
