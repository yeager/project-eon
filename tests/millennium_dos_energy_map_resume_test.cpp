#include "engine/millennium_dos_energy_map_resume_eon.hpp"

#include <cassert>

void test_millennium_dos_energy_map_resume(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-map-return", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 15U},
             {0x7610U, 10U}, {0x76cfU, 0x27U}, {0x8431U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75af, game[0x74af]); put(0x75b0, game[0x74b0]);
    put(0x07d8, 1); put(0x75a9, 0); put(0x75aa, 0x4e); put(0x75ab, 0x83);
    put(0xda1e, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.status_video_segment = 0xa000;
    prior.next_instruction = 0x76ef;
    const auto resumed = resume_millennium_dos_energy_map(game, prior, memory);
    assert(resumed.accepted && !resumed.checkpoint.map_navigation);
    assert(resumed.checkpoint.next_instruction == 0xd3d8 && resumed.checkpoint.next_target == 0x7bcb);
    setup = {"test-energy-map-invalid-cursor", true, {}};
    put(0x07d8, 0);
    assert(memory.apply(setup).accepted);
    assert(!resume_millennium_dos_energy_map(game, prior, memory).accepted);
    setup = {"test-energy-map-invalid-caller", true, {}};
    put(0x07d8, 1); put(0x75aa, 0);
    assert(memory.apply(setup).accepted);
    assert(!resume_millennium_dos_energy_map(game, prior, memory).accepted);
}
