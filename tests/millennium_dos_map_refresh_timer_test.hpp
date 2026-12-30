#pragma once

#include "engine/millennium_dos_map_refresh_timer.hpp"
#include <cassert>

inline void test_millennium_dos_map_refresh_timer(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    auto memory = initial;
    using W = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch state{"map-refresh-timer-fixture", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x40ef}, W::word,
        NativeRuntimeByteOrder::little_endian, 17}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x40e9}, W::word,
        NativeRuntimeByteOrder::little_endian, 12}, {3,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x40eb}, W::word,
        NativeRuntimeByteOrder::little_endian, 13}}};
    assert(memory.apply(state).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.map_function_ten = true; prior.next_instruction = 0xa319;
    const auto timer = finish_millennium_dos_map_refresh_timer(game, prior, memory);
    if (!timer.accepted) throw std::runtime_error(timer.error);
    assert(timer.checkpoint.next_instruction == 0x73d2 && !timer.checkpoint.next_target);
    assert(memory.apply(timer.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x40f5) == 17
        && memory.read_dos_owned_byte(cs, 0x40ef) == 2
        && memory.read_dos_owned_byte(cs, 0x40f1) == 12
        && memory.read_dos_owned_byte(cs, 0x40f3) == 13
        && memory.read_dos_owned_byte(cs, 0x40fb) == 1
        && memory.read_dos_owned_byte(cs, 0x40f9) == 0);
    prior.next_target = 0x415c;
    assert(!finish_millennium_dos_map_refresh_timer(game, prior, memory).accepted);
}
