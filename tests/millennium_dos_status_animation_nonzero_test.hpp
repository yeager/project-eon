#pragma once

#include "engine/millennium_dos_status_animation_nonzero.hpp"
#include <cassert>

// The timer and lookup data are explicit fixtures. No sound playback or
// subsequent text/display completion is asserted.
inline void test_millennium_dos_status_animation_nonzero(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, table = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-nonzero-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa3b7U, 0x35U}, {0x4111U, 0x13U},
             {0x4193U, 0x17U}, {0x4241U, 0x14U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    put(cs, 0xa1a1, W::byte, 5); put(cs, 0xa1a0, W::byte, 1); put(cs, 0xda30, W::byte, 1);
    put(cs, 0xa19e, W::word, 12); put(cs, 0x40f5, W::word, 17);
    put(cs, 0x40d9, W::word, 18); put(cs, 0x40db, W::word, 19);
    put(cs, 0x40ed, W::word, 0); put(cs, 0x1046, W::word, 0); put(cs, 0x1048, W::word, table);
    put(table, 0, W::word, 2);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::main_loop; prior.next_instruction = 0xa3b7;
    const auto entry = begin_millennium_dos_status_animation_sound(game, prior, memory);
    assert(entry.result.accepted && entry.saved_increment == 5
        && entry.result.checkpoint.next_instruction == 0xa3de && entry.result.checkpoint.next_target == 0xd0c9
        && entry.result.checkpoint.status_callsite == prior.status_callsite);
    assert(memory.apply(entry.result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xa1a1) == 0 && memory.read_dos_owned_byte(cs, 0xa19e) == 12);
    prior.status_callsite = MillenniumDosStatusCallsite::none;
    assert(!begin_millennium_dos_status_animation_sound(game, prior, memory).result.accepted);
}
