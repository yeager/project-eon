#include "engine/millennium_dos_research_secondary_input.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_input(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-secondary-input-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7646U, 0x86U}, {0x75c8U, 0x2bU},
             {0x2fbfU, 0x50U}, {0x312fU, 0x10U}, {0x7610U, 0x0aU},
             {0x76cfU, 0x20U}, {0x09faU, 0x51U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75a8, 2); put(0x75a6, 0x2f); put(0x75a7, 0x31); put(0x75a9, 0);
    put(0x07da, 40); put(0x07db, 0); put(0x07dc, 62); put(0x07dd, 0);
    assert(memory.apply(setup).accepted);
    assert(!dispatch_millennium_dos_secondary_input(game, memory, cs, 0x7610, MillenniumDosMouseState{40, 62, 1}));
    const auto hit = sample_millennium_dos_secondary_input(game, memory, cs, 0x7646);
    assert(hit.accepted && hit.callback == 0x9d19 && memory.apply(hit.effects).accepted);
    assert(!dispatch_millennium_dos_secondary_input(game, memory, cs, 0x7610, MillenniumDosMouseState{40, 62, 2}));
    assert(dispatch_millennium_dos_secondary_input(game, memory, cs, 0x7610, MillenniumDosMouseState{40, 62, 1}));
    assert(sample_millennium_dos_secondary_input(game, memory, cs, 0x7646).accepted);
    setup = {"test-secondary-input-outside", true, {}};
    put(0x07dc, 9); // The global list has priority at this position.
    assert(memory.apply(setup).accepted);
    assert(!sample_millennium_dos_secondary_input(game, memory, cs, 0x7646).accepted);
}
