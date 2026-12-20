#include "engine/millennium_dos_energy_map_wait_eon.hpp"

#include <cassert>

void test_millennium_dos_energy_map_wait(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-map-wait", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}, {0x8431U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07d8, 1); put(0x75a9, 0); put(0x75aa, 0x4e); put(0x75ab, 0x83);
    put(0x07f9, 0); put(0x07d9, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.status_video_segment = 0xa000;
    prior.next_instruction = 0x76e9; prior.next_target = 0x0b76;
    assert(!advance_millennium_dos_energy_map_wait(game, prior, memory).accepted);
    const auto held = advance_millennium_dos_energy_map_wait(game, prior, memory, MillenniumDosMouseState{300, 80, 1});
    assert(held.accepted && held.checkpoint.next_instruction == 0x76e9);
    const auto released = advance_millennium_dos_energy_map_wait(game, prior, memory, MillenniumDosMouseState{300, 80, 0});
    assert(released.accepted && released.checkpoint.next_instruction == 0x76ec
        && released.checkpoint.next_target == 0x0bdf);
    setup = {"test-energy-map-wait-invalid", true, {}};
    put(0x07d8, 0);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_energy_map_wait(game, prior, memory, MillenniumDosMouseState{300, 80, 0}).accepted);
}
