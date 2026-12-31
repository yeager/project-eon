#pragma once

#include "engine/millennium_dos_map_loop_release.hpp"
#include <cassert>

inline void test_millennium_dos_map_loop_release(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    auto memory = initial;
    using W = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch state{"map-loop-release-fixture", true, {}};
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        state.effects.push_back({state.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda41, W::byte, 0); put(0x07d8, W::byte, 0);
    put(0x07d9, W::byte, 1); put(0x07f9, W::byte, 0);
    put(0x40f5, W::word, 27); put(0x40d9, W::word, 14); put(0x40db, W::word, 15);
    assert(memory.apply(state).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.map_function_nine = true; prior.next_instruction = 0x73d2;
    assert(!finish_millennium_dos_map_loop_release(game, prior, memory, MillenniumDosMouseState{20, 30, 1}, {}).accepted);
    const auto step = finish_millennium_dos_map_loop_release(game, prior, memory,
        MillenniumDosMouseState{20, 30, 2}, {});
    if (!step.accepted) throw std::runtime_error(step.error);
    assert(step.checkpoint.next_instruction == 0x76e9 && step.checkpoint.next_target == 0x0b76
        && !step.checkpoint.map_function_nine);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07de) == 20
        && memory.read_dos_owned_byte(cs, 0x07e0) == 30
        && memory.read_dos_owned_byte(cs, 0x40ef) == 27
        && memory.read_dos_owned_byte(cs, 0x40f1) == 14
        && memory.read_dos_owned_byte(cs, 0x40f3) == 15
        && memory.read_dos_owned_byte(cs, 0x40fb) == 0);
    auto keyboard = initial;
    state = {"map-loop-keyboard-release", true, {}};
    put(0xda41, W::byte, 0); put(0x07d8, W::byte, 0);
    put(0x07d9, W::byte, 1); put(0x07f9, W::byte, 1);
    put(0x2f23, W::byte, 0); put(0x2f36, W::byte, 0);
    put(0x40f5, W::word, 27); put(0x40d9, W::word, 14); put(0x40db, W::word, 15);
    assert(keyboard.apply(state).accepted);
    assert(!finish_millennium_dos_map_loop_release(game, prior, keyboard, {}, true).accepted);
    const auto released = finish_millennium_dos_map_loop_release(game, prior, keyboard, {}, false);
    assert(released.accepted && released.checkpoint.next_instruction == 0x76e9);
    assert(keyboard.apply(released.effects).accepted);
    assert(keyboard.read_dos_owned_byte(cs, 0x40ef) == 27);
}
