#include "engine/millennium_dos_planet_sound_return.hpp"

#include <cassert>

void test_millennium_dos_planet_sound_return(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-sound-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x8506U, 0x11U}, {0xd0c9U, 0x3bU},
             {0x0124U, 13U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}, {0x76e9U, 7U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x0121, 0); put(0x07d8, 0); put(0xd0c7, 0); put(0xd0c8, 0);
    put(0x0107, 0); put(0x0108, 0xa0); put(0x07f9, 1);
    put(0x2f36, 0); put(0x2f23, 1); put(0x75a9, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_planet_panel = true;
    prior.planet_decimal_field = 2; prior.next_instruction = 0x8506; prior.ax = 0x44;
    auto sound = prepare_millennium_dos_planet_sound(game, prior, memory);
    assert(sound.accepted && sound.checkpoint.next_instruction == 0x0129
        && sound.checkpoint.next_target == 0x91 && sound.effects.effects.size() == 1
        && sound.effects.effects[0].value == 0x0105);
    assert(memory.apply(sound.effects).accepted);
    prior.next_instruction = 0x850c; prior.next_target = 0;
    auto held = advance_millennium_dos_planet_return(game, prior, memory);
    assert(held.accepted && held.checkpoint.next_instruction == 0x850c && held.effects.effects.empty());
    NativeRuntimeEffectBatch release{"test-planet-sound-release", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x2f23}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(release).accepted);
    auto returned = advance_millennium_dos_planet_return(game, prior, memory);
    assert(returned.accepted && returned.checkpoint.next_instruction == 0x8514
        && returned.checkpoint.next_target == 0x0bdf && returned.effects.effects.size() == 1);
    setup = {"test-planet-visible-map-cursor", true, {}};
    put(0x07d8, 1); put(0x75a9, 0); put(0x75aa, 0x3c); put(0x75ab, 0x84);
    assert(memory.apply(setup).accepted);
    prior.next_instruction = 0x76e9; prior.next_target = 0x0b76;
    prior.planet_decimal_field = 2; prior.status_video_segment = 0xa000;
    assert(advance_millennium_dos_planet_map_wait(game, prior, memory).checkpoint.next_instruction == 0x76ec);
    prior.status_video_segment = 0;
    assert(!advance_millennium_dos_planet_map_wait(game, prior, memory).accepted);
    prior.map_planet_panel = false;
    assert(!advance_millennium_dos_planet_return(game, prior, memory).accepted);
}
