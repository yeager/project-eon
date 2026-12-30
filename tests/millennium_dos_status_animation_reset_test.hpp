#pragma once

#include "engine/millennium_dos_status_animation_reset.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_reset(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, table = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-reset-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t v) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, v});
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [start, count] : {std::pair{0xa3b7U, 0x20U}, {0xa3f3U, 0x0fU},
             {0xa347U, 8U}, {0x4111U, 0x13U}, {0x4193U, 0x17U}, {0x4241U, 0x14U}, {0xa553U, 0x47U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    put(cs, 0xa1a1, W::byte, 5); put(cs, 0xa1a0, W::byte, 1); put(cs, 0xda30, W::byte, 1);
    put(cs, 0xa19e, W::word, 3); put(cs, 0x40f5, W::word, 17);
    put(cs, 0x40d9, W::word, 18); put(cs, 0x40db, W::word, 19);
    put(cs, 0x40ed, W::word, 0); put(cs, 0x1046, W::word, 0); put(cs, 0x1048, W::word, table);
    put(table, 0, W::word, 0); put(cs, 0xda31, W::word, 0);
    put(cs, 0xda16, W::byte, 4); put(cs, 0xda17, W::byte, 5); put(cs, 0x27c4, W::word, 0x3000);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::map_loop;
    prior.next_instruction = 0xa3b7;
    const auto reset = reset_millennium_dos_status_animation(game, prior, memory);
    assert(reset.accepted && reset.checkpoint.next_instruction == 0xa352
        && reset.checkpoint.status_callsite == prior.status_callsite);
    assert(memory.apply(reset.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xa1a0) == 0 && memory.read_dos_owned_byte(cs, 0x301a) == 3
        && memory.read_dos_owned_byte(cs, 0x30a8) == 4 && memory.read_dos_owned_byte(cs, 0x30a9) == 5);
    NativeRuntimeEffectBatch nonzero{"status-animation-reset-nonzero", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa1a0}, W::byte, NativeRuntimeByteOrder::little_endian, 1},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, W::word,
            NativeRuntimeByteOrder::little_endian, 4}}};
    assert(memory.apply(nonzero).accepted);
    assert(!reset_millennium_dos_status_animation(game, prior, memory).accepted);
}
