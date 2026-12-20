#include "engine/millennium_dos_resource_status.hpp"

#include <cassert>

void test_millennium_dos_resource_status(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-resource-status-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x821fU, 0x14U}, {0xd0c9U, 0x3bU},
             {0x0124U, 13U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x0121, 0); put(0x07d8, 0); put(0xd0c7, 0); put(0xd0c8, 0);
    put(0x75a8, 3); put(0x75a6, 0xe7); put(0x75a7, 0x30);
    put(0x75aa, 0x80); put(0x75ab, 0x81); put(0x0107, 0); put(0x0108, 0xa0);
    put(0x07f9, 1); put(0x2f36, 0); put(0x2f23, 1); put(0x75a9, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_resource_panel = true; prior.resource_phase = 4;
    prior.cx = 0x8180; prior.next_instruction = 0x8222; prior.ax = 0x0109;
    const auto sound = prepare_millennium_dos_resource_sound(game, prior, memory);
    assert(sound.accepted && sound.checkpoint.next_instruction == 0x0129
        && sound.effects.effects[0].value == 0x0109 && memory.apply(sound.effects).accepted);
    prior.next_instruction = 0x8228; prior.next_target = 0;
    const auto held = advance_millennium_dos_resource_return(game, prior, memory);
    assert(held.accepted && held.checkpoint.next_instruction == 0x8228 && held.effects.effects.empty());
    setup = {"test-resource-status-release", true, {}};
    put(0x2f23, 0);
    assert(memory.apply(setup).accepted);
    const auto released = advance_millennium_dos_resource_return(game, prior, memory);
    assert(released.accepted && released.checkpoint.next_instruction == 0x8230
        && released.checkpoint.next_target == 0x0bdf && memory.apply(released.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x75a9) == 0);
    setup = {"test-resource-visible-map-wait", true, {}};
    for (unsigned i = 0; i < 7; ++i) put(0x76e9U + i, game[0x75e9U + i]);
    for (unsigned i = 0; i < 0x26; ++i) put(0x820dU + i, game[0x810dU + i]);
    put(0x07d8, 1); put(0x2f23, 1);
    assert(memory.apply(setup).accepted);
    prior.next_instruction = 0x76e9; prior.next_target = 0x0b76; prior.status_video_segment = 0xa000;
    const auto visible_held = advance_millennium_dos_resource_map_wait(game, prior, memory);
    assert(visible_held.accepted && visible_held.checkpoint.next_instruction == 0x76e9);
    setup = {"test-resource-visible-map-release", true, {}};
    put(0x2f23, 0);
    assert(memory.apply(setup).accepted);
    const auto visible_release = advance_millennium_dos_resource_map_wait(game, prior, memory);
    assert(visible_release.accepted && visible_release.checkpoint.next_instruction == 0x76ec
        && visible_release.checkpoint.next_target == 0x0bdf);
    prior.resource_phase = 3;
    assert(!prepare_millennium_dos_resource_sound(game, prior, memory).accepted);
}
