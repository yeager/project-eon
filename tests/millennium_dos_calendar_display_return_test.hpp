#pragma once

#include "engine/millennium_dos_calendar_display_return_eon.hpp"
#include <cassert>

inline void test_millennium_dos_calendar_display_return(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-calendar-display-return", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x4f3bU, 0x0aU}, {0x7beeU, 0x0cU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda1b, 1); put(0xda03, 1); put(0x4f07, 1);
    assert(memory.apply(setup).accepted);
    // Isolated renderer-return contract. Actual pixel rendering has its own
    // source-bound tests in the common status renderer.
    MillenniumDosPostGxSequenceCheckpoint rendered;
    rendered.generation = 1; rendered.game_segment = cs; rendered.status_update_dispatch = true;
    rendered.calendar_display_active = true; rendered.next_instruction = 0x4f3b;
    auto detached = rendered; detached.calendar_display_active = false;
    assert(!finish_millennium_dos_calendar_display(game, detached, memory).accepted);
    auto step = finish_millennium_dos_calendar_display(game, rendered, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0x7bf6
        && step.checkpoint.next_target == 0xa337 && !step.checkpoint.calendar_display_active);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda1b) == 0 && memory.read_dos_owned_byte(cs, 0xda03) == 0);
    assert(!finish_millennium_dos_calendar_display(game, rendered, memory).accepted);
}
