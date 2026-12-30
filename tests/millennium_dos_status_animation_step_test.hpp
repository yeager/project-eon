#pragma once

#include "engine/millennium_dos_status_animation_step_eon.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_step(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-status-animation-step", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa337U, 0x31U}, {0xa370U, 0x16U},
             {0xa43eU, 0x26U}, {0xa553U, 0x47U}, {0xad4cU, 0x3bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x40f9, 2); put(0x40fa, 1); put(0xa1a1, 0);
    put(0xda30, 1); put(0xa1a0, 0);
    put(0xa6c0, 0x5c); put(0xa6c1, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.next_instruction = 0xa456; prior.next_target = 0xad4c;
    auto step = advance_millennium_dos_status_animation_step(game, prior, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0xa37a && step.checkpoint.ax == 2);
    auto edge = memory;
    assert(edge.apply(step.effects).accepted);
    assert(edge.read_dos_owned_byte(cs, 0xa6c0) == 0x5e);
    assert(edge.read_dos_owned_byte(cs, 0xabda) == 0x60 + ((0xa4 * 0x5e) >> 8));
    NativeRuntimeEffectBatch boundary{"test-status-animation-boundary", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa6c0}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0x5e}}};
    assert(memory.apply(boundary).accepted);
    step = advance_millennium_dos_status_animation_step(game, prior, memory);
    assert(step.accepted && memory.apply(step.effects).accepted
        && memory.read_dos_owned_byte(cs, 0xa1a0) == 1
        && memory.read_dos_owned_byte(cs, 0xa6c0) == 0x60);
    prior.next_target = 0;
    assert(!advance_millennium_dos_status_animation_step(game, prior, memory).accepted);
}
