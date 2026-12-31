#pragma once

#include "engine/millennium_dos_map_loop_wait.hpp"
#include <cassert>

inline void test_millennium_dos_map_loop_wait(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    auto memory = initial;
    NativeRuntimeEffectBatch state{"map-loop-wait-fixture", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07f9}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(state).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.next_instruction = 0x76e9; prior.next_target = 0x0b76;
    const auto held = advance_millennium_dos_map_loop_wait(game, prior, memory, MillenniumDosMouseState{20, 30, 2});
    assert(held.accepted && held.checkpoint.next_instruction == 0x76e9);
    const auto released = advance_millennium_dos_map_loop_wait(game, prior, memory, MillenniumDosMouseState{20, 30, 0});
    assert(released.accepted && released.checkpoint.next_instruction == 0x76ec && released.checkpoint.next_target == 0x0bdf);
    assert(!advance_millennium_dos_map_loop_wait(game, prior, memory, {}).accepted);
    state={"map-loop-keyboard",true,{
        {1,{NativeRuntimeAddressSpace::dos_segmented,cs,0x07f9},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,1},
        {2,{NativeRuntimeAddressSpace::dos_segmented,cs,0x2f23},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,0},
        {3,{NativeRuntimeAddressSpace::dos_segmented,cs,0x2f36},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,1}}};
    assert(memory.apply(state).accepted);
    const auto key_held=advance_millennium_dos_map_loop_wait(game,prior,memory,{});
    assert(key_held.accepted && key_held.checkpoint.next_instruction==0x76e9);
    state={"map-loop-key-released",true,{{1,{NativeRuntimeAddressSpace::dos_segmented,cs,0x2f36},
        MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,0}}};
    assert(memory.apply(state).accepted);
    const auto key_released=advance_millennium_dos_map_loop_wait(game,prior,memory,{});
    assert(key_released.accepted && key_released.checkpoint.next_instruction==0x76ec);
}
