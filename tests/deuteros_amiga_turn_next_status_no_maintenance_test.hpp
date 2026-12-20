#pragma once

#include "engine/deuteros_amiga_turn_next_status_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_next_status_no_maintenance(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, "no-maintenance-flag", 0x20292, Width::byte, 0);
    set(memory, "no-maintenance-status", 0x19dfe, Width::byte, 0);
    set(memory, "no-maintenance-counter", 0x1bf30, Width::byte, 4);
    for (unsigned i = 0; i < 98; ++i)
        set(memory, "no-maintenance-kind-" + std::to_string(i), 0x1a379 + i * 0x18, Width::byte, 0);
    DeuterosAmigaResearchTurnStatusEon status;
    status.accepted = true; status.status = 0; status.stop_before_address = 0x23660;
    const auto returned = advance_deuteros_research_turn_status_return(status, memory);
    assert(returned.accepted && !returned.maintenance_pending && returned.stop_before_address == 0x23cfe);
    auto rejected = memory;
    set(rejected, "no-maintenance-pending", 0x20292, Width::byte, 1);
    const auto revision = rejected.revision();
    assert(!advance_deuteros_turn_next_status_scan(returned, rejected).accepted && rejected.revision() == revision);
    const auto scan = advance_deuteros_turn_next_status_scan(returned, memory);
    assert(scan.accepted && !scan.record_found && scan.index == 98 && read(memory, 0x1bf30, 1) == 5);
}
} // namespace eon::test
