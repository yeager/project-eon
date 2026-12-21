#include "engine/millennium_dos_empty_base_slot_click.hpp"
#include <cassert>
#include <iostream>

inline void test_millennium_dos_empty_base_slot_click(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"empty-slot-fixture", true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [start, count] : {std::pair{0x8cf9U, 0x23U}, {0x317fU, 0x40U},
             {0x0b76U, 0x27U}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, W::byte, game[start - 0x100U + i]);
    put(0x0112, W::word, 4); put(0xda20, W::word, 0x12cc); put(0x12e8, W::byte, 0);
    put(0x75a6, W::word, 0x317f); put(0x75a8, W::byte, 9); put(0x75aa, W::word, 0x8cf9);
    put(0x07d8, W::byte, 0); put(0x07d9, W::byte, 1); put(0x07f9, W::byte, 0);
    for (unsigned i = 0; i < 8; ++i) {
        put(0x1354 + 4*i, W::word, 0); put(0x1356 + 4*i, W::word, 0);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = false;
    prior.next_instruction = 0x76e8; prior.next_target = 0x8cf9; prior.cx = 0x8cf9;
    for (unsigned i = 0; i < 8; ++i) {
        setup = {"empty-slot-hit-" + std::to_string(i), true, {}};
        put(0xda13, W::byte, i); put(0x75a9, W::byte, 0x98 + i);
        assert(memory.apply(setup).accepted);
        const auto start = begin_millennium_dos_empty_base_slot_click(game, memory, prior);
        assert(start.accepted && start.checkpoint.next_instruction == 0x8d18);
        assert(memory.apply(start.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda24) == ((0x1354 + 4*i) & 255));
        const auto held = wait_millennium_dos_empty_base_slot_click(game, memory, start.checkpoint,
            MillenniumDosMouseState{0, 0, 1});
        assert(held.accepted && held.checkpoint.next_instruction == 0x8d18);
        const auto released = wait_millennium_dos_empty_base_slot_click(game, memory, held.checkpoint,
            MillenniumDosMouseState{0, 0, 0});
        assert(released.accepted && released.checkpoint.next_instruction == 0x76e9);
        const auto resumed = wait_millennium_dos_empty_base_slot_click(game, memory, released.checkpoint,
            MillenniumDosMouseState{0, 0, 0});
        assert(resumed.accepted && resumed.checkpoint.next_instruction == 0x76ec);
        assert(!wait_millennium_dos_empty_base_slot_click(game, memory, start.checkpoint,
            MillenniumDosMouseState{0, 0, 4}).accepted);
    }
    setup = {"occupied", true, {}}; put(0x1354 + 4*7, W::word, 4);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_empty_base_slot_click(game, memory, prior).accepted);
}
