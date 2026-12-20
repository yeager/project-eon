#include "engine/millennium_dos_research_keyboard.hpp"

#include <cassert>

void test_millennium_dos_research_keyboard(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-keyboard-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value));
        put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9eceU, 8U}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07d9, 1); put(0x07f9, 1); put(0xda13, 1); put(0xda1e, 1);
    word(0x09f0, 0); word(0x07de, 50); word(0x07e0, 60);
    word(0x07e2, 0); word(0x07e4, 100); word(0x07e6, 0); word(0x07e8, 100);
    put(0x41aa, 0); put(0x2f23, 1);
    for (unsigned i = 0; i < 13; ++i) { put(0x2f31U + i, 0); put(0x07ecU + i, 0); }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_research_list = true; prior.next_instruction = 0x760f; prior.next_target = 0x9ece;
    const auto poll = poll_millennium_dos_research_keyboard(game, prior, memory);
    assert(poll.accepted && poll.left && poll.x == 50 && poll.y == 60);
    assert(memory.apply(poll.effects).accepted);
    const auto repeat = poll_millennium_dos_research_keyboard(game, prior, memory);
    assert(repeat.accepted && repeat.left && memory.apply(repeat.effects).accepted);
    prior.next_target = 0xba77;
    assert(!poll_millennium_dos_research_keyboard(game, prior, memory).accepted);
}
