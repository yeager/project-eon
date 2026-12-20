#pragma once

#include "engine/deuteros_amiga_research_ship_status_tick_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_ship_status_tick(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "tick-mode", 0x232de, Width::byte, 1);
    set(memory, "tick-word", 0x13810, Width::word, 0x8001);
    set(memory, "tick-stage", 0x13813, Width::byte, 1);
    set(memory, "tick-fraction", 0x13815, Width::byte, 0);
    set(memory, "tick-flags", 0x13901, Width::byte, 0);
    DeuterosResearchShipScanEon scan;
    scan.accepted = scan.ship_found = true; scan.generation = 1; scan.pulse = 2;
    scan.ship_address = 0x13810; scan.dbra_count = 97; scan.stop_before_address = 0x23638;
    auto carry = memory;
    set(carry, "tick-carry", 0x13815, Width::byte, 128);
    const auto advanced = advance_deuteros_research_ship_status_tick(scan, carry);
    assert(advanced.accepted && advanced.carry && advanced.stop_before_address == 0x23434
        && read(carry, 0x13815, 1) == 0);
    auto idle = memory;
    set(idle, "tick-idle", 0x13813, Width::byte, 0);
    const auto revision = idle.revision();
    const auto boundary = advance_deuteros_research_ship_status_tick(scan, idle);
    assert(boundary.accepted && boundary.stop_before_address == 0x23502 && idle.revision() == revision);
    auto invalid = memory;
    set(invalid, "tick-invalid", 0x13810, Width::word, 1);
    assert(!advance_deuteros_research_ship_status_tick(scan, invalid).accepted);
    auto corrupt = memory;
    set(corrupt, "tick-corrupt", 0x23420, Width::byte, *read(corrupt, 0x23420, 1) ^ 1U);
    assert(!advance_deuteros_research_ship_status_tick(scan, corrupt).accepted);
    const auto plain = advance_deuteros_research_ship_status_tick(scan, memory);
    assert(plain.accepted && !plain.carry && plain.stop_before_address == 0x2363c
        && read(memory, 0x13815, 1) == 128);
}
} // namespace eon::test
