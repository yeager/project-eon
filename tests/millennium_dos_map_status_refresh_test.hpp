#pragma once

#include "engine/millennium_dos_map_status_refresh.hpp"
#include <cassert>

// The supplied initial memory must contain the admitted game image at CS=$4000.
inline void test_millennium_dos_map_status_refresh(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    auto memory = initial;
    using W = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch state{"map-status-refresh-fixture", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xdb14}, W::byte,
        NativeRuntimeByteOrder::little_endian, 0}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xdb12}, W::byte,
        NativeRuntimeByteOrder::little_endian, 0}, {3,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda26}, W::byte,
        NativeRuntimeByteOrder::little_endian, 8}, {4,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x40f5}, W::word,
        NativeRuntimeByteOrder::little_endian, 13}}};
    assert(memory.apply(state).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.map_function_nine = true; prior.next_instruction = 0x73cf; prior.next_target = 0xa2a0;
    const auto refresh = prepare_millennium_dos_map_status_refresh(game, prior, memory);
    if (!refresh.accepted) throw std::runtime_error(refresh.error);
    assert(refresh.checkpoint.next_instruction == 0xa2e7 && refresh.checkpoint.next_target == 0xbcf4);
    assert(memory.apply(refresh.effects).accepted);
    // 13 -> 10 -> 7, with the original low two bits retained for the column.
    assert(memory.read_dos_owned_byte(cs, 0xda31) == 7
        && memory.read_dos_owned_byte(cs, 0xdb12) == 6);
    prior.next_target = 0;
    assert(!prepare_millennium_dos_map_status_refresh(game, prior, memory).accepted);
}
