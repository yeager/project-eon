#pragma once

#include "engine/deuteros_amiga_research_pause_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_research_pause_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    NativeRuntimeEffectBatch seed{"research-pause-return-fixture", true, {}};
    const auto add = [&seed](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x22292, MemoryTransferElementWidth::longword, 12);
    add(0x2229e, MemoryTransferElementWidth::word, 16);
    add(0x137f6, MemoryTransferElementWidth::byte, 0);
    add(0x20291, MemoryTransferElementWidth::byte, 1);
    assert(memory.apply(seed).accepted);
    DeuterosAmigaResearchSelectorEon selected;
    selected.accepted = true; selected.generation = 1; selected.host_event_count = 2;
    selected.selection.sequence = 3; selected.selection.selector_identity = 12;
    selected.selection.selector_index = 16;
    DeuterosAmigaCallbackSelectorReturnEonCheckpoint returned;
    returned.generation = 1; returned.eon_applied = true; returned.stop_before_address = 0x22bbc;
    auto busy = memory;
    assert(busy.apply({"research-pause-busy", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x137f6},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    const auto checksum = busy.checksum();
    assert(!advance_deuteros_amiga_research_pause_return(selected, returned, busy).accepted
        && busy.checksum() == checksum);
    const auto resumed = advance_deuteros_amiga_research_pause_return(selected, returned, memory);
    assert(resumed.accepted && !resumed.original_execution_observed
        && resumed.stop_before_address == 0x4057a && resumed.selection_sequence == 3
        && read(memory, 0x20291, 1) == 0);
}
} // namespace eon::test
