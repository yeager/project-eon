#pragma once

#include "engine/deuteros_amiga_clock_active_sequence_draw_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_clock_active_sequence_draw(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    for (unsigned frame = 0; frame < 8; ++frame) {
        auto memory = original;
        using Width = MemoryTransferElementWidth;
        NativeRuntimeEffectBatch setup{"clock-active-sequence-fixture", true, {}};
        const auto add = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        add(0x202ba, Width::byte, frame * 8U + 4U); add(0x1c396, Width::byte, 1);
        add(0x410d8, Width::longword, 0x50000);
        assert(memory.apply(setup).accepted);
        const auto counter = advance_deuteros_amiga_title_vblank_counter(1, frame + 1U, memory);
        assert(counter.accepted);
        DeuterosAmigaGraphicsEonCheckpoint display;
        display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
        auto inactive = memory;
        assert(inactive.apply({"clock-active-disabled", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c396}, Width::byte,
            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
        const auto revision = inactive.revision();
        assert(!advance_deuteros_clock_active_sequence_draw(1, frame + 1U, counter, display, inactive).accepted
            && inactive.revision() == revision);
        const auto draw = advance_deuteros_clock_active_sequence_draw(1, frame + 1U, counter, display, memory);
        if (!draw.accepted) throw std::runtime_error(draw.error);
        assert(draw.accepted && draw.eon_copied && !draw.original_execution_observed
            && draw.image_index == 81U + frame && draw.destination == 0x50783
            && draw.stop_before_address == 0x203a4);
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned column = 0; column < 3; ++column)
                for (unsigned plane = 0; plane < 4; ++plane)
                    assert(read(memory, draw.destination + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read(memory, draw.source + row * 0x70U + column * 4U + plane, 1));
    }
}
} // namespace eon::test
