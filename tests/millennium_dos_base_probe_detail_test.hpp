#pragma once

#include "engine/millennium_dos_base_probe_detail.hpp"
#include <cassert>

// Graphics return is a fixture here. The actual $5b1f renderer is exercised
// by the existing live host tests.
inline void test_millennium_dos_base_probe_detail(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"probe-detail-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [start, count] : {std::pair{0x8528U, 0x86U}, {0x8cf9U, 0x56U},
             {0x8d4fU, 0x2dU}, {0x317fU, 0x40U}, {0x76cfU, 0x1aU},
             {0x5a7bU, 0x21U}, {0x5b04U, 0x0bU}, {0x58f8U, 4U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    assert(memory.apply(setup).accepted);
    for (const unsigned kind : {0U, 1U}) {
        setup = {"probe-detail-object-" + std::to_string(kind), true, {}};
        put(cs, 0x0112, W::word, 4); put(cs, 0x0114, W::word, pool);
        put(cs, 0xda20, W::word, 0x12cc); put(cs, 0x12e8, W::byte, 0);
        put(cs, 0xda13, W::byte, 0); put(cs, 0x75a6, W::word, 0x317f);
        put(cs, 0x75a8, W::byte, 9); put(cs, 0x75a9, W::byte, 0x98);
        put(cs, 0x75aa, W::word, 0x8cf9); put(cs, 0x07d8, W::byte, 0);
        put(cs, 0x1354, W::word, 4); put(cs, 0x1356, W::word, 1);
        // The first template is the docked probe. The second template
        // supplies a separate selector fixture for the $5a7b mapping.
        const unsigned source = kind ? 0x8c02U : 0x8be6U;
        put(pool, 4, W::byte, 1); put(pool, 4 + 0x19, W::byte, game[source - 0x100U + 0x19]);
        put(pool, 4 + 0x1a, W::word, 2); put(pool, 4 + 0x4f, W::byte, 0);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
        prior.next_instruction = 0x76e8; prior.next_target = 0x8cf9; prior.cx = 0x8cf9;
        const auto selected = select_millennium_dos_base_probe(game, memory, prior);
        assert(selected.accepted && memory.apply(selected.effects).accepted);
        const auto icon = begin_millennium_dos_base_probe_detail(game, memory, selected.checkpoint);
        assert(icon.accepted && icon.checkpoint.next_instruction == 0x8d55
            && icon.checkpoint.next_target == 0x5b1f && icon.checkpoint.ax == 0x10);
        MillenniumDosPostGxEgaReturnCheckpoint receipt;
        receipt.generation = 1; receipt.game_segment = cs;
        receipt.next_instruction = 0x5b94; receipt.ax = receipt.previous_value = 3;
        auto invalid = receipt; ++invalid.generation;
        assert(!finish_millennium_dos_base_probe_icon(game, memory, icon.checkpoint, invalid).accepted);
        const auto appearance = finish_millennium_dos_base_probe_icon(game, memory, icon.checkpoint, receipt);
        assert(appearance.accepted && appearance.checkpoint.next_target == 0x5a7b
            && appearance.checkpoint.ax == game[source - 0x100U + 0x19]);
        const auto graphic = advance_millennium_dos_base_probe_appearance(game, memory, appearance.checkpoint);
        assert(graphic.accepted && graphic.checkpoint.next_instruction == 0x5b04
            && graphic.checkpoint.ax == 0x7cU + kind && graphic.checkpoint.si == 0x5902U + 4U * kind);
        auto detached = appearance.checkpoint; detached.ax = 3;
        assert(!advance_millennium_dos_base_probe_appearance(game, memory, detached).accepted);
    }
}
