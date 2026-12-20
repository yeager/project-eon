#pragma once

#include "engine/deuteros_amiga_production_status_indexed_first_glyph_call_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_production_status_indexed_first_glyph_call(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"indexed-first-glyph-fixture", true, {}};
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
    DeuterosAmigaProductionStatusLayoutReturnEon layout;
    layout.accepted = layout.eon_applied = true;
    layout.generation = layout.selection_sequence = layout.host_event_count = 1;
    layout.branch = DeuterosAmigaProductionStatusLayoutBranchEon::indexed;
    layout.status_word = 1; layout.descriptor = 0x197c2;
    layout.cursor = 0x5187f; layout.stop_before_address = 0x24dd0;
    const auto entry = advance_deuteros_amiga_production_status_indexed_text_entry(layout, display, memory);
    assert(entry.accepted);
    const auto revision = memory.revision();
    const auto call = advance_deuteros_amiga_production_status_indexed_first_glyph_call(entry, display, memory);
    assert(call.accepted && call.eon_resolved && !call.original_execution_observed
        && call.glyph == 'N' && call.cursor == 0x5187f && call.return_address == 0x1ff54
        && call.stop_before_address == 0x1fbe6 && memory.revision() == revision);
    auto stale = entry;
    ++stale.generation;
    assert(!advance_deuteros_amiga_production_status_indexed_first_glyph_call(stale, display, memory).accepted);
    const auto byte = read(memory, 0x1ff42, 1);
    assert(byte && memory.apply({"indexed-first-glyph-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ff42}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    assert(!advance_deuteros_amiga_production_status_indexed_first_glyph_call(entry, display, memory).accepted);
}
} // namespace eon::test
