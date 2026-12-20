#include "engine/millennium_dos_f5_bulletin_prefix.hpp"

#include <cassert>

void test_millennium_dos_f5_bulletin_prefix(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f5-bulletin-prefix", true, {}};
    const auto put = [&](std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x76e8U, 0x0dU}, {0x7597U, 0x0fU},
             {0xbe28U, 3U}, {0x52f9U, 0x24U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda05, 4);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = segment;
    sequence.next_instruction = 0x76e8; sequence.next_target = sequence.cx = 0x7597;
    sequence.ax = 0x1234;
    const auto result = begin_millennium_dos_f5_bulletin(game, sequence, memory);
    assert(result.accepted && result.checkpoint.map_navigation && result.checkpoint.ax == 0x1202
        && result.checkpoint.next_instruction == 0xbe2b && result.checkpoint.next_target == 0x52f9);
    sequence.cx = 0x7598;
    assert(!begin_millennium_dos_f5_bulletin(game, sequence, memory).accepted);
    sequence.cx = 0x7597;
    setup = {"test-f5-bulletin-corruption", true, {}}; put(0xbe28, 0);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_f5_bulletin(game, sequence, memory).accepted);
}
