#pragma once

#include "engine/millennium_dos_status_animation_controls.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_controls(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const eon::NativeRuntimeMemory& initial, const eon::MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds) {
    using namespace eon;
    auto memory = initial;
    NativeRuntimeEffectBatch setup{"status-controls-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa3e4U, 0x0bU}, {0x068aU, 0x1cU}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(bs, i, W::byte, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, W::byte, driver[i]);
    put(cs, 0x116, W::word, bs); put(0, 0x24c, W::word, 0); put(0, 0x24e, W::word, ds);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = vga.generation; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::main_loop;
    prior.next_instruction = 0xa3ea; prior.next_target = 0x068a; prior.ax = 0xcf;
    const auto result = advance_millennium_dos_status_animation_controls(game, bank, driver, ds, vga, prior, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.memory && result.checkpoint.next_instruction == 0xa3ea && !result.checkpoint.next_target
        && result.checkpoint.status_callsite == prior.status_callsite
        && result.memory->read_dos_owned_byte(cs, 0x05ca) == 0x37
        && result.memory->read_dos_owned_byte(cs, 0x05cb) == 0x0d
        && result.memory->read_dos_owned_byte(cs, 0x05cc) == static_cast<std::uint8_t>(bs));
    ++prior.ax;
    assert(!advance_millennium_dos_status_animation_controls(game, bank, driver, ds, vga, prior, memory).accepted);
}
