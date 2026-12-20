#include "engine/millennium_dos_research_object_entry.hpp"

#include <cassert>

void test_millennium_dos_research_object_entry(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, objects = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-object-entry-source", true, {}};
    const auto put = [&](std::uint16_t segment, std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xaf50U, 0x87U}, {0xadacU, 9U},
             {0xade5U, 0x40U}, {0xb01bU, 0x50U}, {0x76d7U, 0x19U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            put(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    // Controlled object state with the original type-one mask and copied rows.
    for (unsigned i = 0; i < 24; ++i) put(cs, static_cast<std::uint16_t>(0xadb5U + i), game[0xace5U + i]);
    put(cs, 0xda05, 4); put(cs, 0xda3a, 1); put(cs, 0xda1e, 7); put(cs, 0xda13, 0);
    put(cs, 0x07d8, 0); put(cs, 0x75a9, 0x78); put(cs, 0x75aa, 0x1b); put(cs, 0x75ab, 0xb0);
    put(cs, 0x75a6, 0xb5); put(cs, 0x75a7, 0xad); put(cs, 0x75a8, 3);
    put(cs, 0xda2a, 0); put(cs, 0xda2b, 0x10); put(cs, 0x0114, 0); put(cs, 0x0115, 0x50);
    put(objects, 0x1000, 1); put(objects, 0x100f, 4); put(objects, 0x101a, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0x76e8; prior.next_target = prior.cx = 0xb01b;
    const auto result = advance_millennium_dos_research_object_entry(game, prior, memory);
    assert(result.accepted && result.checkpoint.next_instruction == 0xb060
        && result.checkpoint.next_target == 0x4d2c && result.checkpoint.ax == 5);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda2e) == 4 && memory.read_dos_owned_byte(cs, 0xda13) == 5);
    setup = {"test-research-object-entry-unsupported-category", true, {}};
    put(cs, 0xda13, 0); put(objects, 0x101a, 8);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_object_entry(game, prior, memory).accepted);
}
