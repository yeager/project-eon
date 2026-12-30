#pragma once

#include "engine/millennium_dos_map_loop_cursor.hpp"
#include "engine/millennium_dos_logical_pointer.hpp"
#include <cassert>

inline void test_millennium_dos_map_loop_cursor(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& memory, const eon::MillenniumDosVirtualVgaEonCheckpoint& vga) {
    using namespace eon;
    MillenniumDosLogicalPointer pointer;
    assert(!pointer.sample(std::nullopt));
    pointer.set_position(100, 50);
    assert(!pointer.current());
    assert(pointer.sample(MillenniumDosMouseState{20, 30, 0}));
    pointer.set_position(100, 50);
    const auto pressed = pointer.sample(MillenniumDosMouseState{20, 30, 1});
    assert(pressed && pressed->x == 100 && pressed->y == 50 && pressed->buttons == 1);
    const auto moved = pointer.sample(MillenniumDosMouseState{21, 30, 0});
    assert(moved && moved->x == 21 && moved->y == 30 && moved->buttons == 0);
    pointer.reset();
    assert(!pointer.current());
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
    prior.next_instruction = 0xd40c; prior.next_target = 0x76f0;
    prior.ax = 0x3b; prior.si = 0x2fc7;
    assert(!finish_millennium_dos_function_key_cursor(game, prior, owned, vga, {}).accepted);
    prior.si = 0x2fbf; prior.ax = 0x45;
    assert(!finish_millennium_dos_function_key_cursor(game, prior, owned, vga, {}).accepted);
}
