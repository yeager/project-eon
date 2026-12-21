#pragma once

#include "engine/deuteros_amiga_research_turn_status_after_label_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_status_after_label(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"research-status-label-fixture", true, {}};
    const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x22d34, Width::word, 5); put(0x19d24, Width::longword, 0x19dfc); put(0x19dfc, Width::word, 0);
    put(0x1f98e, Width::byte, 0); put(0x1f168, Width::longword, 0x50000);
    put(0x1f97c, Width::longword, 0x1c482); put(0x1f99c, Width::longword, 0x1f46e);
    put(0x1f9a0, Width::longword, 1); put(0x1c5da, Width::word, 0x0c33);
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned plane = 0; plane < 4; ++plane)
                put(0x5186dU + x + row * 0x28U + plane * 0x1f40U, Width::byte, 0xff);
    assert(memory.apply(setup).accepted);
    DeuterosTurnPostQueueFlagsEon flags;
    flags.accepted = true; flags.stop_before_address = 0x23e28;
    const auto dispatch = advance_deuteros_turn_mode_dispatch(flags, memory);
    const auto entry = advance_deuteros_research_turn_mode_entry(dispatch, memory);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    const auto position = advance_deuteros_research_turn_text_position(entry, display, memory);
    const auto color = advance_deuteros_research_turn_color(position, memory);
    const auto first = advance_deuteros_research_turn_first_glyph(entry, position, color, display, memory);
    assert(first.accepted);
    auto label = advance_deuteros_research_turn_glyph_continue(first, display, memory);
    for (unsigned i = 0; label.accepted && !label.terminated && i < 8; ++i)
        label = advance_deuteros_research_turn_glyph_continue(label, display, memory);
    assert(label.accepted && label.terminated);
    for (const auto& pair : {std::pair{0U, 0U}, std::pair{2U, 2U}, std::pair{1U, 0U}}) {
        auto branch = memory;
        assert(branch.apply({"research-status-branch", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte,
                NativeRuntimeByteOrder::big_endian, pair.first},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte,
                NativeRuntimeByteOrder::big_endian, pair.second}}}).accepted);
        const auto result = advance_deuteros_research_turn_status_after_label(label, display, branch);
        assert(result.accepted);
        if (pair.first != pair.second)
            assert(result.stop_before_address == 0x25298 && read(branch, 0x19e01, 1) == pair.first);
        else if (pair.first == 2) assert(result.stop_before_address == 0x25374);
        else assert(result.stop_before_address == 0x25372 && read(branch, 0x1f98c, 1) == 0);
    }
    auto invalid = label; invalid.terminated = false;
    const auto revision = memory.revision();
    assert(!advance_deuteros_research_turn_status_after_label(invalid, display, memory).accepted
        && memory.revision() == revision);
}
} // namespace eon::test
