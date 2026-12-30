#pragma once

#include "engine/millennium_dos_map_refresh_sound.hpp"
#include "engine/millennium_dos_status_animation_table.hpp"
#include <cassert>

inline void test_millennium_dos_map_refresh_sound(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bank = 0x5000;
    auto memory = initial;
    using W = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch state{"map-refresh-sound-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        state.effects.push_back({state.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(cs, 0x0116, W::word, bank); put(cs, 0xda31, W::word, 0);
    put(cs, 0x27c4, W::word, 0x8000); put(cs, 0x8002, W::word, 3);
    put(cs, 0x801a, W::byte, 0);
    put(cs, 0xda41, W::byte, 0);
    put(cs, 0xdb16, W::word, 0);
    put(bank, 6, W::word, 0x1234); put(cs, 0xdad7, W::byte, 2);
    put(cs, 0xda05, W::byte, 3); put(cs, 0xda30, W::byte, 0);
    for (unsigned i = 0; i < 0x2a; ++i) put(cs, 0xda6f + i, W::byte, i);
    assert(memory.apply(state).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.map_function_nine = true; prior.next_instruction = 0xa2e7;
    prior.next_target = 0xbcf4; prior.ax = 4;
    const auto result = finish_millennium_dos_map_refresh_sound(game, prior, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(!result.checkpoint.next_target && result.checkpoint.next_instruction == 0xa2e7);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda41) == 1
        && memory.read_dos_owned_byte(cs, 0xdad7) == 3
        && memory.read_dos_owned_byte(cs, 0xda46) == 2
        && memory.read_dos_owned_byte(cs, 0xda48) == 0x34
        && memory.read_dos_owned_byte(cs, 0xda49) == 0x12
        && memory.read_dos_owned_byte(cs, 0xda4a) == 0x54
        && memory.read_dos_owned_byte(cs, 0xda75) == 0);
    const auto record = advance_millennium_dos_map_refresh_record(game, result.checkpoint, memory);
    if (!record.accepted) throw std::runtime_error(record.error);
    assert(record.checkpoint.next_instruction == 0xad2a && record.checkpoint.next_target == 0xabe6);
    assert(memory.apply(record.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x801a) == 1
        && memory.read_dos_owned_byte(cs, 0xa19e) == 1
        && memory.read_dos_owned_byte(cs, 0xa6c0) == 0);
    auto returned = record.checkpoint;
    returned.next_target = 0;
    const auto table = finish_millennium_dos_status_animation_table(game, record.checkpoint, memory);
    if (!table.accepted) throw std::runtime_error(table.error);
    assert(memory.apply(table.effects).accepted);
    const auto reset = finish_millennium_dos_map_refresh_reset(game, returned, memory);
    if (!reset.accepted) throw std::runtime_error(reset.error);
    assert(reset.checkpoint.next_instruction == 0xa319 && !reset.checkpoint.next_target);
    assert(memory.apply(reset.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xabd8) == 0x34
        && memory.read_dos_owned_byte(cs, 0xabda) == 0x60);
    prior.ax = 3;
    assert(!finish_millennium_dos_map_refresh_sound(game, prior, memory).accepted);
}
