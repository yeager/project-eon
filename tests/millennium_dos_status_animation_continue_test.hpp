#pragma once

#include "engine/millennium_dos_status_animation_continue.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_continue(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    using W = MemoryTransferElementWidth;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-continue-fixture", true, {}};
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0xa3d7; at < 0xa40e; ++at) put(at, W::byte, game[at - 0x100U]);
    put(0xda30, W::byte, 1); put(0xa1a1, W::byte, 0); put(0xa19e, W::word, 12);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::map_loop;
    prior.next_instruction = 0xa3de;
    for (const auto& [instruction, target] : {std::pair{0xa3e4U, 0x4d3bU}, {0xa3eaU, 0x068aU},
             {0xa3efU, 0x0700U}, {0xa3f2U, 0x05ceU}}) {
        const auto step = advance_millennium_dos_status_animation_services(game, prior, memory, 5);
        assert(step.accepted && step.checkpoint.next_instruction == instruction
            && step.checkpoint.next_target == target && step.checkpoint.status_callsite == prior.status_callsite);
        prior = step.checkpoint;
        // The fixture acknowledges each service independently.
        prior.next_target = 0;
    }
    auto done = advance_millennium_dos_status_animation_services(game, prior, memory, 5);
    assert(done.accepted && done.checkpoint.next_instruction == 0xa40c
        && done.checkpoint.next_target == 0xacfe);
    assert(memory.apply(done.effects).accepted && memory.read_dos_owned_byte(cs, 0xa19e) == 7);
    auto empty = advance_millennium_dos_status_animation_services(game, prior, memory, 7);
    assert(empty.accepted && empty.checkpoint.next_instruction == 0xa3fc
        && empty.checkpoint.next_target == 0x4111);
    assert(!advance_millennium_dos_status_animation_services(game, prior, memory, 11).accepted);
    prior.next_instruction = 0xa3de;
    prior.status_animation_stage = MillenniumDosStatusAnimationStage::rectangle_returned;
    const auto controls = advance_millennium_dos_status_animation_services(game, prior, memory, 5);
    assert(controls.accepted && controls.checkpoint.next_instruction == 0xa3ea
        && controls.checkpoint.next_target == 0x068a);
}
