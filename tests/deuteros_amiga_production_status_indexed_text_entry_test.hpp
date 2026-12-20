#pragma once

#include "engine/deuteros_amiga_production_status_indexed_text_entry_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_production_status_indexed_text_entry(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"indexed-status-text-fixture", true, {}};
    const auto add = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x19d1e, Width::longword, 0x19dc6); add(0x19dc6, Width::word, 1);
    add(0x1f168, Width::longword, 0x50000); add(0x1f974, Width::longword, 0x5187f);
    assert(memory.apply(setup).accepted);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    DeuterosAmigaProductionStatusLayoutReturnEon previous;
    previous.accepted = previous.eon_applied = true;
    previous.generation = previous.selection_sequence = previous.host_event_count = 1;
    previous.branch = DeuterosAmigaProductionStatusLayoutBranchEon::indexed;
    previous.status_word = 1; previous.descriptor = 0x197c2;
    previous.cursor = 0x5187f; previous.stop_before_address = 0x24dd0;
    const auto revision = memory.revision();
    const auto result = advance_deuteros_amiga_production_status_indexed_text_entry(previous, display, memory);
    assert(result.accepted && result.stream == 0x40cbc && result.table_index == 0
        && result.stop_before_address == 0x1ff1a && memory.revision() == revision);
    auto damaged = memory;
    const auto byte = read(damaged, 0x240ce, 1);
    assert(byte && damaged.apply({"indexed-status-text-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x240ce}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    assert(!advance_deuteros_amiga_production_status_indexed_text_entry(previous, display, damaged).accepted);
    assert(damaged.apply({"indexed-status-text-other", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c3}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    assert(!advance_deuteros_amiga_production_status_indexed_text_entry(previous, display, damaged).accepted);
}
} // namespace eon::test
