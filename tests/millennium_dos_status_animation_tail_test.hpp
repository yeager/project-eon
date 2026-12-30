#pragma once

#include "engine/millennium_dos_status_animation_tail.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_tail(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver, const eon::MillenniumDosVirtualVgaEonCheckpoint& vga) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-tail-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, W::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa3f2U, 0x4cU}, {0xacfeU, 8U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < 0x18; ++i) put(0x6c3 + i, game[0x5c3 + i]);
    for (const auto& [start, count] : {std::pair{0x073cU, 0x42U}, {0x04efU, 0x4bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xabc4, 0); put(0xda30, 1); put(0xda05, 4);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::main_loop;
    prior.status_animation_stage = MillenniumDosStatusAnimationStage::marker_pending;
    prior.status_animation_saved_increment = 5;
    prior.next_instruction = 0xa40c; prior.next_target = 0xacfe; prior.ax = 5;
    auto returned = finish_millennium_dos_status_animation_marker(game, prior, memory);
    assert(returned.accepted && returned.checkpoint.next_instruction == 0xa40c
        && !returned.checkpoint.next_target);
    returned.checkpoint.status_animation_stage = MillenniumDosStatusAnimationStage::marker_returned;
    auto background = prepare_millennium_dos_status_animation_tail_background(game, returned.checkpoint, memory);
    assert(background.accepted && background.checkpoint.next_instruction == 0xa412
        && background.checkpoint.next_target == 0x06cf && background.checkpoint.ax == 1
        && background.checkpoint.status_callsite == prior.status_callsite);
    auto colour_memory = memory;
    NativeRuntimeEffectBatch driver_setup{"status-tail-driver", true, {}};
    constexpr std::uint16_t ds = 0x6000;
    const auto write = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        driver_setup.effects.push_back({driver_setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < driver.size(); ++i) write(ds, i, W::byte, driver[i]);
    write(0, 0x24c, W::word, 0); write(0, 0x24e, W::word, ds);
    assert(colour_memory.apply(driver_setup).accepted);
    auto call = background.checkpoint;
    call.status_animation_stage = MillenniumDosStatusAnimationStage::background_pending;
    call.status_animation_saved_increment = 5;
    const auto bg = finish_millennium_dos_status_animation_colour(game, call, colour_memory, driver, ds);
    assert(bg.accepted && colour_memory.apply(bg.effects).accepted
        && colour_memory.read_dos_owned_byte(cs, 0x11f) == 1);
    call = bg.checkpoint; call.status_animation_stage = MillenniumDosStatusAnimationStage::background_returned;
    const auto fg_call = prepare_millennium_dos_status_animation_tail_foreground(game, call, colour_memory);
    assert(fg_call.accepted && fg_call.checkpoint.next_target == 0x6c3);
    call = fg_call.checkpoint; call.status_animation_stage = MillenniumDosStatusAnimationStage::foreground_pending;
    const auto fg = finish_millennium_dos_status_animation_colour(game, call, colour_memory, driver, ds);
    assert(fg.accepted && colour_memory.apply(fg.effects).accepted
        && colour_memory.read_dos_owned_byte(cs, 0x11e) == 15);
    call = fg.checkpoint; call.status_animation_stage = MillenniumDosStatusAnimationStage::foreground_returned;
    const auto position = prepare_millennium_dos_status_animation_position(game, call, colour_memory);
    assert(position.accepted && position.checkpoint.next_instruction == 0xa41e
        && position.checkpoint.next_target == 0x073c && position.checkpoint.ax == 0x121e);
    call = position.checkpoint; call.status_animation_stage = MillenniumDosStatusAnimationStage::position_pending;
    const auto positioned = finish_millennium_dos_status_animation_position(game, call, colour_memory, driver, ds, vga);
    assert(positioned.accepted && colour_memory.apply(positioned.effects).accepted
        && colour_memory.read_dos_owned_byte(cs, 0x5c8) == 0);
    auto positioned_memory = colour_memory;
    NativeRuntimeEffectBatch record{"status-tail-record", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda20}, W::word,
        NativeRuntimeByteOrder::little_endian, 0x8000}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x8020}, W::word,
        NativeRuntimeByteOrder::little_endian, 123}, {3,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x5c8}, W::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(positioned_memory.apply(record).accepted);
    call = fg.checkpoint; call.status_animation_stage = MillenniumDosStatusAnimationStage::position_returned;
    call.next_instruction = 0xa41e; call.next_target = 0;
    const auto progress = prepare_millennium_dos_status_animation_progress(game, call, positioned_memory);
    assert(progress.accepted && progress.checkpoint.ax == 99
        && progress.checkpoint.next_instruction == 0xa438 && progress.checkpoint.next_target == 0x0700);
    NativeRuntimeEffectBatch visible{"status-animation-marker-visible", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xabc4}, W::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(visible).accepted);
    assert(!finish_millennium_dos_status_animation_marker(game, prior, memory).accepted);
}
