#include "engine/millennium_dos_secondary_assignment.hpp"

#include <cassert>

void test_millennium_dos_secondary_assignment(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, row = 0x2aa6;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-secondary-assignment", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9ff1U, 0x93U}, {0x9750U, 8U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda1e, 0); put(0xda13, 6); word(0xda20, 0x12cc);
    word(0x9726, 1); word(0x972c, row); word(0x972a, row); word(0x972e, 38);
    put(0x288c, 5); word(0x288e, 0x47); put(0x2894, 3);
    put(row + 1, 0); word(row + 2, 8); put(row + 4, 0); put(row + 7, 100); put(0xdad8, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.secondary_list_active = true; prior.next_instruction = 0x9ff1;
    auto result = assign_millennium_dos_secondary_production(game, prior, memory);
    assert(result.accepted && result.checkpoint.next_instruction == 0x7fcd);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x2894) == 0x43);
    assert(memory.read_dos_owned_byte(cs, 0xdb02) == 1 && memory.read_dos_owned_byte(cs, 0xdb03) == 2);
    assert(memory.read_dos_owned_byte(cs, 0xdb00) == 8);
    setup = {"test-secondary-assignment-busy", true, {}};
    put(0xdad8, 1);
    assert(memory.apply(setup).accepted);
    assert(!assign_millennium_dos_secondary_production(game, prior, memory).accepted);
    prior.next_instruction = 0x9f1d;
    assert(!assign_millennium_dos_secondary_production(game, prior, memory).accepted);
}
