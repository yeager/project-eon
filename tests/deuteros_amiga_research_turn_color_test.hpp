#pragma once

#include "engine/deuteros_amiga_research_turn_color_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_color(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"research-turn-color-fixture", true, {}};
    const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x22d34, Width::word, 5); put(0x19d24, Width::longword, 0x19dfc);
    put(0x1f98e, Width::byte, 0); put(0x1f168, Width::longword, 0x50000);
    assert(memory.apply(setup).accepted);
    DeuterosTurnPostQueueFlagsEon flags;
    flags.accepted = true; flags.stop_before_address = 0x23e28;
    const auto dispatch = advance_deuteros_turn_mode_dispatch(flags, memory);
    const auto entry = advance_deuteros_research_turn_mode_entry(dispatch, memory);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    const auto position = advance_deuteros_research_turn_text_position(entry, display, memory);
    assert(position.accepted);
    auto broken = memory;
    const auto byte = read(broken, 0x1f9ae, 1);
    assert(byte && broken.apply({"research-turn-color-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f9ae}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    const auto revision = broken.revision();
    assert(!advance_deuteros_research_turn_color(position, broken).accepted && broken.revision() == revision);
    const auto color = advance_deuteros_research_turn_color(position, memory);
    assert(color.accepted && color.stop_before_address == 0x252f4 && color.background == 0x1f8ec
        && color.foreground == 0x1f964 && read(memory, 0x1f970, 4) == color.background
        && read(memory, 0x1f96c, 4) == color.foreground);
}
} // namespace eon::test
