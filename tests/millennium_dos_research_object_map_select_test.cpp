#include "engine/millennium_dos_research_object_map_select.hpp"

#include <cassert>

void test_millennium_dos_research_object_map_select(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, objects = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-map-select-source", true, {}};
    const auto put = [&](std::uint16_t segment, std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xaf50U, 0x24U}, {0x5cb5U, 0x68U},
             {0x76d7U, 0x19U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            put(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (unsigned i = 0; i < 4; ++i)
        put(cs, static_cast<std::uint16_t>(0x31c7U + i), game[0x30c7U + i]);
    put(cs, 0x31cb, 0x42); put(cs, 0x31cc, 0); put(cs, 0x31cd, 0x50); put(cs, 0x31ce, 0xaf);
    put(cs, 0xda05, 4); put(cs, 0x07d8, 0); put(cs, 0xda13, 0);
    put(cs, 0x75ac, 0xc7); put(cs, 0x75ad, 0x31); put(cs, 0x75ae, 1);
    put(cs, 0x75a9, 0x42); put(cs, 0x75aa, 0x50); put(cs, 0x75ab, 0xaf);
    put(cs, 0x0114, 0); put(cs, 0x0115, 0x50); put(cs, 0x8ce9, 0); put(cs, 0x8cea, 0x10);
    put(objects, 0x1000, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0x76e8; prior.next_target = prior.cx = 0xaf50;
    const auto result = advance_millennium_dos_research_object_map_select(game, prior, memory);
    assert(result.accepted && result.checkpoint.map_navigation && result.checkpoint.next_instruction == 0xaf6e
        && result.checkpoint.next_target == 0x4e80);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda2a) == 0
        && memory.read_dos_owned_byte(cs, 0xda2b) == 0x10
        && memory.read_dos_owned_byte(cs, 0xda3a) == 1);
    setup = {"test-research-map-select-detached-row", true, {}};
    put(cs, 0x31cc, 1);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_object_map_select(game, prior, memory).accepted);
}
