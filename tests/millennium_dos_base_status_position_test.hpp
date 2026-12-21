#pragma once

#include "engine/millennium_dos_base_status_position.hpp"
#include <cassert>

// Original media are provided by the existing Millennium media harness.
inline void test_millennium_dos_base_status_position(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ds = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"base-status-position-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    assert(game.size() == 54391 && driver.size() == 2040);
    for (const auto& [start, count] : {std::pair{0x85e8U, 0x11U}, {0x05f1U, 0x61U},
             {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, driver[i]);
    word(cs, 0x0107, 0xa000); word(cs, 0x75a6, 0x30cf); put(cs, 0x75a8, 3);
    put(cs, 0x07d8, 0); put(cs, 0x7c12, 0x16); put(cs, 0x7c15, 0x10); put(cs, 0x7c17, 0);
    word(0, 0x024c, 0); word(0, 0x024e, ds);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.cx = 0x85d4; prior.ax = 0x72; prior.next_instruction = 0x85e8;
    const auto result = prepare_millennium_dos_base_status_position(game, driver, memory, ds, prior);
    assert(result.accepted && result.checkpoint.next_instruction == 0x85f9
        && !result.checkpoint.next_target);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7c13) == 0x1e);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 6);
    assert(memory.read_dos_owned_byte(cs, 0x7c16) == 0x0c);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0x18);
    assert(memory.read_dos_owned_byte(cs, 0x05cc) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x05cd) == 0x40);
    auto detached = prior; ++detached.cx;
    assert(!prepare_millennium_dos_base_status_position(game, driver, memory, ds, detached).accepted);
    assert(!prepare_millennium_dos_base_status_position(game, driver, memory, 0, prior).accepted);
    setup = {"base-status-position-bad-code", true, {}};
    put(cs, 0x85e8, static_cast<std::uint8_t>(game[0x84e8] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_base_status_position(game, driver, memory, ds, prior).accepted);
}
