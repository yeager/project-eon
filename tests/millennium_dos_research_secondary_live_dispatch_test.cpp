#include "engine/millennium_dos_research_secondary_live_dispatch.hpp"
#include "engine/millennium_dos_research_secondary_services.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_live_dispatch(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-secondary-live-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU},
             {0x09faU, 0x29U}, {0x9f03U, 0x1eU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75b3, 3); put(0x75b4, 0x9f); put(0xda1e, 2);
    put(0x07d9, 1); put(0x07f9, 0);
    put(0x9726, 1); put(0x9727, 0);
    for (const auto& [at, value] : {std::pair{0x07e2U, 8U}, {0x07e4U, 0x70U},
             {0x07e5U, 2U}, {0x07e6U, 8U}, {0x07e8U, 0xbcU}}) put(at, value);
    for (const unsigned at : {0x07e3U, 0x07e7U, 0x07e9U}) put(at, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true;
    prior.next_instruction = 0xd3d5; prior.next_target = 0x7601;
    const auto state = dispatch_millennium_dos_game_state(game, prior, memory);
    assert(state.accepted && state.checkpoint.next_instruction == 0x760f
        && state.checkpoint.next_target == 0x9f03 && state.checkpoint.ax == 0x9f03);
    prior = state.checkpoint;
    const auto run = [&](std::uint16_t buttons) {
        return dispatch_millennium_dos_research_secondary_live(
            game, prior, memory, MillenniumDosMouseState{900, 2, buttons});
    };
    assert(!dispatch_millennium_dos_research_secondary_live(game, prior, memory, std::nullopt).accepted);
    const auto hover = run(0);
    assert(hover.accepted && hover.checkpoint.next_instruction == 0xa0d6 && !hover.checkpoint.next_target);
    const auto left = run(3);
    assert(left.accepted && left.checkpoint.next_instruction == 0x9f1a && left.checkpoint.next_target == 0x9ebc);
    const auto right = run(2);
    assert(right.accepted && right.checkpoint.next_instruction == 0x9fee && right.checkpoint.next_target == 0x9ebc);
    assert(memory.apply(right.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07de) == 0x70);
    assert(memory.read_dos_owned_byte(cs, 0x07df) == 2);
    assert(memory.read_dos_owned_byte(cs, 0x07e0) == 8);
    assert(memory.read_dos_owned_byte(cs, 0x9726) == 0);
    setup = {"test-secondary-live-wrong-table", true, {}};
    put(0x75b3, 0);
    assert(memory.apply(setup).accepted && !run(1).accepted);

    NativeRuntimeEffectBatch buffer{"test-secondary-owned-screen", true, {}};
    for (unsigned i = 0; i < 0xbe00U; ++i)
        buffer.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::dos_segmented, 0x5000, i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, game[i]});
    assert(memory.apply(buffer).accepted);
    const auto saved = fingerprint_millennium_dos_secondary_screen(memory, 0x5000, 0);
    assert(saved && !fingerprint_millennium_dos_secondary_screen(memory, 0x5000, 0x4201));
    buffer = {"test-secondary-screen-overwrite", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x5000, 0},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint16_t>(game[0] ^ 0xffU)}}};
    assert(memory.apply(buffer).accepted);
    assert(fingerprint_millennium_dos_secondary_screen(memory, 0x5000, 0) != saved);
}
