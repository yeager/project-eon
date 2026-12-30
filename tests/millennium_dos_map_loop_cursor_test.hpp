#pragma once

#include "engine/millennium_dos_map_loop_cursor.hpp"
#include <cassert>

inline void test_millennium_dos_map_loop_cursor(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& memory, const eon::MillenniumDosVirtualVgaEonCheckpoint& vga) {
    using namespace eon;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = vga.generation; prior.game_segment = 0x4000;
    prior.map_navigation = true; prior.map_function_nine = true;
    prior.next_instruction = 0x76ec; prior.next_target = 0x0bdf;
    // Missing host mouse state must leave the cursor service pending.
    auto owned = memory;
    NativeRuntimeEffectBatch state{"map-cursor-no-input", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x4000, 0x07f9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(owned.apply(state).accepted);
    assert(!finish_millennium_dos_map_loop_cursor(game, prior, owned, vga, {}).accepted);
    prior.next_target = 0;
    assert(!finish_millennium_dos_map_loop_cursor(game, prior, owned, vga, MillenniumDosMouseState{}).accepted);
}
