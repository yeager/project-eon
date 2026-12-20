#pragma once

#include "engine/deuteros_amiga_research_after_ship_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_after_ship_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "after-scan-selector", 0x232de, Width::byte, 1);
    set(memory, "after-scan-project", 0x19dff, Width::byte, 0);
    set(memory, "after-scan-tech", 0x19dfc, Width::word, 0);
    set(memory, "after-scan-status", 0x19dfe, Width::byte, 3);
    DeuterosResearchShipScanEon scan;
    scan.accepted = true; scan.generation = 1; scan.pulse = 2;
    scan.index = 98; scan.dbra_count = 0xffff; scan.stop_before_address = 0x23648;
    auto no_tech = memory;
    set(no_tech, "after-scan-project-active", 0x19dff, Width::byte, 1);
    set(no_tech, "after-scan-progress", 0x19e56, Width::byte, 0);
    const auto blocked = advance_deuteros_research_after_ship_scan(scan, no_tech);
    assert(blocked.accepted && blocked.status == 3 && blocked.stop_before_address == 0x2368c);
    auto corrupt = memory;
    set(corrupt, "after-scan-corrupt", 0x23cf6, Width::byte, *read(corrupt, 0x23cf6, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_after_ship_scan(scan, corrupt).accepted && corrupt.revision() == revision);
    const auto idle = advance_deuteros_research_after_ship_scan(scan, memory);
    assert(idle.accepted && idle.status == 0 && idle.stop_before_address == 0x23660
        && read(memory, 0x19dfe, 1) == 0);
}
} // namespace eon::test
