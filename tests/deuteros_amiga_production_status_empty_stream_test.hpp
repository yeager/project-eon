#pragma once

#include "engine/deuteros_amiga_production_status_empty_stream_eon.hpp"
#include <cassert>

// Use the original-media state after the layout return. Other branches
// remain outside this adapter and must reject without changing memory.
inline void test_deuteros_amiga_production_status_empty_stream(
    const eon::DeuterosAmigaProductionStatusLayoutReturnEon& previous,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto invalid = previous;
    invalid.stop_before_address = 0;
    assert(!advance_deuteros_amiga_production_status_empty_stream(invalid, memory).accepted);
    if (previous.branch != DeuterosAmigaProductionStatusLayoutBranchEon::empty) {
        assert(!advance_deuteros_amiga_production_status_empty_stream(previous, memory).accepted);
        assert(memory.checksum() == checksum);
        return;
    }
    const auto language = read(memory, 0x1c5da, 2);
    if (!language) throw std::runtime_error("Production empty stream fixture language is unowned");
    const auto result = advance_deuteros_amiga_production_status_empty_stream(previous, memory);
    if (!result.accepted) throw std::runtime_error("Production empty stream fixture: " + result.error);
    assert(result.eon_resolved && !result.original_execution_observed && result.table_index == 0x4a
        && result.stream == (*language == 0x0c33 ? 0x1cab0U : *language == 0x0d0c ? 0x1caf8U : 0x1caf3U)
        && result.return_address == 0x24dfa && result.stop_before_address == 0x1fa00);
    auto damaged = memory;
    const auto byte = read(damaged, result.stream, 1);
    if (!byte) throw std::runtime_error("Production empty stream fixture source is unowned");
    const auto changed = damaged.apply({"test-production-empty-stream-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, result.stream}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}});
    if (!changed.accepted) throw std::runtime_error(changed.error);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_empty_stream(previous, damaged).accepted
        && damaged.checksum() == damaged_checksum && memory.checksum() == checksum);
}
