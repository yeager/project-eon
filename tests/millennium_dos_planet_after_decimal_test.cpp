#include "engine/millennium_dos_planet_after_decimal.hpp"

#include <cassert>

void test_millennium_dos_planet_after_decimal(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> gx) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-after-decimal-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value)); put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x843cU, 0xdbU}, {0x068aU, 0x1cU}, {0x05f1U, 0x20U},
             {0x5ab3U, 9U}, {0x5b1fU, 0x1bU}, {0x55b0U + 0x44U * 6U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    word(cs, 0x0116, data); put(cs, 0xda05, 4); word(cs, 0xda20, 0x12cc);
    put(cs, 0x12e5, 0); put(cs, 0x12cc, 0); put(cs, 0x12d4, 1); put(cs, 0x12d5, 1); put(cs, 0x12cd, 0);
    word(cs, 0x12ce, 17); put(cs, 0x12d2, 0); put(cs, 0x75a8, 1); word(cs, 0x75a6, 0x306f);
    put(cs, 0x7c12, 0x16); word(cs, 0x7c13, 0x180c); put(cs, 0x7c15, 0x10);
    put(cs, 0x7c16, 4); put(cs, 0x7c17, 0); word(cs, 0x105c, 180);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_planet_panel = true;
    prior.planet_decimal_field = 2; prior.planet_indexed_drawn = {18, 6};
    prior.planet_life_index = 0x70;
    prior.next_instruction = 0x84e9; prior.ax = 257;
    const auto call = prepare_millennium_dos_planet_life_gx(game, bank, gx, memory, prior);
    assert(call.accepted && call.checkpoint.next_instruction == 0x8503
        && call.checkpoint.next_target == 0x5ab3 && !call.checkpoint.ax);
    const auto index = prepare_millennium_dos_planet_life_gx(game, bank, gx, memory, call.checkpoint);
    assert(index.accepted && index.checkpoint.next_instruction == 0x5ab8
        && index.checkpoint.next_target == 0x5b1f && index.checkpoint.ax == 0x44);
    prior.planet_decimal_field = 1;
    assert(!prepare_millennium_dos_planet_life_gx(game, bank, gx, memory, prior).accepted);
}
