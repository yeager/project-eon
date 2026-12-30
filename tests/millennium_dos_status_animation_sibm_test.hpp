#pragma once

#include "engine/millennium_dos_energy_sound_return_eon.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_sibm(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ds = 0x6000, slot = 0x7000;
    using W = MemoryTransferElementWidth;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-sibm-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa3d7U, 0x10U}, {0xd0c9U, 0x3bU},
             {0xcf8fU, 0x10U}, {0xcfc7U, 0x16U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, W::byte, driver[i]);
    // Load the immutable image first. Runtime driver variables below lie
    // inside that image and must be separate writes in the next batch.
    const auto loaded = memory.apply(setup);
    if (!loaded.accepted) throw std::runtime_error(loaded.error);
    setup = {"status-animation-sibm-state", true, {}};
    put(cs, 0x121, W::byte, 0); put(cs, 0x7d8, W::byte, 0);
    put(cs, 0xd0c7, W::word, 0x010b);
    put(ds, 0xcd, W::byte, 1); put(ds, 0x71, W::byte, 1);
    put(ds, 0x72, W::word, 0); put(ds, 0x74, W::word, slot); put(slot, 1, W::byte, 0);
    const auto initialized = memory.apply(setup);
    if (!initialized.accepted) throw std::runtime_error(initialized.error);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::main_loop;
    prior.status_animation_stage = MillenniumDosStatusAnimationStage::sound_pending;
    prior.status_animation_saved_increment = 5; prior.next_instruction = 0xa3de;
    prior.next_target = 0xd0c9; prior.ax = 0x0b;
    const auto prepared = prepare_millennium_dos_status_animation_sibm(game, prior, memory);
    assert(prepared.accepted && prepared.checkpoint.next_instruction == 0x0129
        && prepared.checkpoint.next_target == 0x91);
    auto request = prepared.checkpoint;
    request.next_instruction = 0xcf98; request.next_target = 0x95; request.ax = 0x0e;
    const auto finished = finish_millennium_dos_status_animation_sibm(game, request, memory, driver, ds);
    assert(finished.accepted && finished.checkpoint.next_instruction == 0xa3de
        && !finished.checkpoint.next_target && finished.checkpoint.status_animation_saved_increment == 5);
    NativeRuntimeEffectBatch active{"status-animation-active-slot", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, slot, 1}, W::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(active).accepted);
    assert(!finish_millennium_dos_status_animation_sibm(game, request, memory, driver, ds).accepted);
    NativeRuntimeEffectBatch skip{"status-animation-skip", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x121}, W::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(skip).accepted);
    const auto skipped = prepare_millennium_dos_status_animation_sibm(game, prior, memory);
    assert(skipped.accepted && skipped.checkpoint.next_instruction == 0xa3de
        && !skipped.checkpoint.next_target);
    prior.status_animation_saved_increment = 0;
    assert(!prepare_millennium_dos_status_animation_sibm(game, prior, memory).accepted);
}
