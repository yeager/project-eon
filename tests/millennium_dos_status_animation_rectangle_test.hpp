#pragma once

#include "engine/millennium_dos_status_animation_rectangle.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ds = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-rectangle-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa3d7U, 0x10U}, {0x4d3bU, 0x3bU},
             {0x06cfU, 0x0cU}, {0x4b4aU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, W::byte, driver[i]);
    put(0, 0x24c, W::word, 0); put(0, 0x24e, W::word, ds);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::main_loop;
    prior.next_instruction = 0xa3e4; prior.next_target = 0x4d3b; prior.ax = 0x26;
    const auto entry = prepare_millennium_dos_status_animation_rectangle(game, prior, memory);
    assert(entry.accepted && entry.checkpoint.si == 0x4b4a && entry.checkpoint.ax == 12);
    const auto finish = finish_millennium_dos_status_animation_rectangle(game, entry.checkpoint, memory, driver, ds);
    if (!finish.accepted) throw std::runtime_error(finish.error);
    assert(finish.accepted && finish.checkpoint.next_instruction == 0xa3de
        && !finish.checkpoint.next_target && finish.checkpoint.status_callsite == prior.status_callsite);
    assert(memory.apply(finish.effects).accepted && memory.read_dos_owned_byte(cs, 0x11f) == 12);
    prior.ax = 0x25;
    assert(!prepare_millennium_dos_status_animation_rectangle(game, prior, memory).accepted);
}
