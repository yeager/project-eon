#include "engine/millennium_dos_secondary_assignment_empty_status.hpp"

#include <cassert>

void test_millennium_dos_secondary_assignment_empty_status(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-empty-status", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x809aU, 0x17U}, {0x80b1U, 4U}, {0x7c20U, 0x0cU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda20, 0xcc); put(0xda21, 0x12); put(0xda13, 0);
    put(0x1302, 0); put(0x1303, 0); put(0x1306, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.map_research_panel = true; prior.next_instruction = 0x809a;
    const auto call = advance_millennium_dos_secondary_assignment_empty_status(game, memory, prior);
    assert(call.accepted && call.target == 0x05e9 && call.argument == 0x7c12
        && call.return_instruction == 0x80b1);
    assert(memory.apply(call.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7c13) == 0x15);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 0x17);
    assert(memory.read_dos_owned_byte(cs, 0x7c16) == 0x0c);
    prior.next_target = 0x05e9;
    assert(!advance_millennium_dos_secondary_assignment_empty_status(game, memory, prior).accepted);
    prior.next_target = 0;
    setup = {"test-empty-status-detached", true, {}};
    put(0x1302, 1);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_secondary_assignment_empty_status(game, memory, prior).accepted);
}
