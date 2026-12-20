#include "engine/millennium_dos_energy_map_poll_eon.hpp"

#include <cassert>

void test_millennium_dos_energy_map_poll(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-map-poll", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x0f05U, 7U}, {0xd3dbU, 0x31U},
        {0xd3cfU, 9U}, {0x0b5bU, 0x0cU}, {0x0ebbU, 0x1fU}, {0x09faU, 0x51U},
        {0x0a4bU, 0x98U}, {0x7601U, 15U}, {0x75afU, 2U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07f9, 0); put(0x07de, 0x2c); put(0x07df, 1);
    put(0x07e0, 80); put(0x07e1, 0);
    put(0x07da, 150); put(0x07db, 0); put(0x07dc, 80); put(0x07dd, 0);
    put(0x07e2, 0); put(0x07e3, 0); put(0x07e4, 0x7f); put(0x07e5, 2);
    put(0x07e6, 0); put(0x07e7, 0); put(0x07e8, 199); put(0x07e9, 0);
    put(0xda1e, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xd3db; prior.next_target = 0x0f05;
    const auto idle = advance_millennium_dos_energy_map_poll(game, prior, memory, MillenniumDosMouseState{300, 80, 0});
    assert(idle.accepted && idle.checkpoint.next_instruction == 0x760f
        && idle.checkpoint.next_target == 0x7610);
    const auto moved = advance_millennium_dos_energy_map_poll(game, prior, memory, MillenniumDosMouseState{320, 80, 0});
    assert(moved.accepted && moved.checkpoint.next_instruction == 0x0ecd
        && moved.checkpoint.next_target == 0x0124 && memory.apply(moved.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07de) == 0x40);
    assert(!advance_millennium_dos_energy_map_poll(game, prior, memory).accepted);
}
