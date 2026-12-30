#pragma once

#include "engine/millennium_dos_calendar_display_prefix_eon.hpp"
#include <cassert>

inline void test_millennium_dos_calendar_display_prefix(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-calendar-display-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7be2U, 0x18U}, {0x4f26U, 0x1fU}, {0x52f9U, 0x1aU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda03, 1); put(0xda1b, 1); put(0xda16, 1); put(0xda17, 1);
    put(0xda18, 0xe8); put(0xda19, 7); put(0xda1c, 31);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.status_update_dispatch = true;
    sequence.next_instruction = 0x7be2;
    const auto step = begin_millennium_dos_calendar_display(game, sequence, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0x4f3b
        && step.checkpoint.next_target == 0x52f9);
    // Neither acknowledgement is written before the renderer returns.
    assert(memory.read_dos_owned_byte(cs, 0xda03) == 1
        && memory.read_dos_owned_byte(cs, 0xda1b) == 1);
    assert(memory.apply(step.effects).accepted && memory.read_dos_owned_byte(cs, 0xda1d) == 0);
    auto detached = sequence; detached.status_update_dispatch = false;
    assert(!begin_millennium_dos_calendar_display(game, detached, memory).accepted);
    NativeRuntimeMemory absent;
    assert(!begin_millennium_dos_calendar_display(game, sequence, absent).accepted);
}
