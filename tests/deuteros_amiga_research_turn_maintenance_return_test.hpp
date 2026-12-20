#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_maintenance_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at,
        MemoryTransferElementWidth width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    using Width = MemoryTransferElementWidth;
    set(memory, "maintenance-return-pending", 0x20292, Width::byte, 0);
    DeuterosResearchTurnMaintenanceScanEon scan;
    scan.accepted = true; scan.index = 170; scan.dbra_count = 0xffff; scan.stop_before_address = 0x237d6;
    assert(!return_deuteros_research_turn_maintenance_scan(scan, memory, 0x900000).accepted);
    // The test supplies an owned synthetic caller stack.
    set(memory, "maintenance-return-stack", 0x900000, Width::longword, 0x23cfe);
    const auto returned = return_deuteros_research_turn_maintenance_scan(scan, memory, 0x900000);
    assert(returned.accepted && returned.stack_after == 0x900004
        && returned.return_address == 0x23cfe && returned.next_call_target == 0x2384e);
    auto corrupt = memory;
    set(corrupt, "maintenance-return-corrupt", 0x2384e, Width::byte, *read(corrupt, 0x2384e, 1) ^ 1U);
    assert(!return_deuteros_research_turn_maintenance_scan(scan, corrupt, 0x900000).accepted);
    set(memory, "maintenance-return-wrong-stack", 0x900000, Width::longword, 0x23cfa);
    assert(!return_deuteros_research_turn_maintenance_scan(scan, memory, 0x900000).accepted);
}
} // namespace eon::test
