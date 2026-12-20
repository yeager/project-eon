#pragma once

#include "engine/deuteros_amiga_turn_next_status_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_next_status_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "next-status-counter", 0x1bf30, Width::byte, 255);
    for (unsigned i = 0; i < 98; ++i)
        set(memory, "next-status-kind-" + std::to_string(i), 0x1a379 + i * 0x18, Width::byte, 0);
    set(memory, "next-status-kind-active", 0x1a379 + 2 * 0x18, Width::byte, 1);
    set(memory, "next-status-timer", 0x1a376 + 2 * 0x18 + 8, Width::word, 3);
    DeuterosResearchTurnMaintenanceScanEon maintenance;
    maintenance.accepted = true; maintenance.index = 170; maintenance.dbra_count = 0xffff;
    maintenance.stop_before_address = 0x237d6;
    auto empty = memory;
    set(empty, "next-status-empty", 0x1a379 + 2 * 0x18, Width::byte, 0);
    const auto done = advance_deuteros_turn_next_status_scan(maintenance, empty);
    assert(done.accepted && !done.record_found && done.index == 98 && done.stop_before_address == 0x238e0);
    const auto found = advance_deuteros_turn_next_status_scan(maintenance, memory);
    assert(found.accepted && found.record_found && found.index == 2 && found.counter == 1
        && found.stop_before_address == 0x23880 && read(memory, 0x1bf30, 1) == 1);
    auto corrupt = memory;
    set(corrupt, "next-status-corrupt", 0x23cfa, Width::byte, *read(corrupt, 0x23cfa, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_turn_next_status_scan(maintenance, corrupt).accepted
        && corrupt.revision() == revision);
}
} // namespace eon::test
