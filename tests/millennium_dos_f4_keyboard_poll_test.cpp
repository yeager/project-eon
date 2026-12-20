#include "engine/millennium_dos_f4_keyboard_poll.hpp"

#include <cassert>

void test_millennium_dos_f4_keyboard_poll(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-keyboard-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, unsigned value) {
        put(at, static_cast<std::uint8_t>(value));
        put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0xba77U, 0x0eU}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U},
             {0x0ebbU, 0x1fU}, {0x0c0aU, 0x0dU}, {0x0be7U, 0x23U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07d9, 1); put(0x07f9, 1); put(0x41aa, 0);
    word(0x09f0, 0); word(0x07de, 160); word(0x07e0, 64);
    word(0x07da, 80); word(0x07dc, 64); put(0x07d8, 1);
    word(0x07e2, 0); word(0x07e4, 624); word(0x07e6, 8); word(0x07e8, 188);
    put(0x2f23, 0);
    for (unsigned i = 0; i < 13; ++i) {
        put(0x2f31U + i, i == 6 ? 1 : 0);
        put(0x07ecU + i, game[0x06ecU + i]);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = segment; prior.eon_owned = true;
    prior.next_instruction = 0x760f; prior.next_target = 0xba77;
    auto poll = poll_millennium_dos_f4_keyboard(game, prior, memory);
    assert(poll.accepted && !poll.left && poll.x == 161 && poll.y == 64);
    assert(memory.apply(poll.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x09f0) == 4);
    assert(memory.read_dos_owned_byte(segment, 0x07de) == 161);
    // Repeat polls sample the second fire key without moving the cursor.
    NativeRuntimeEffectBatch key{"test-f4-keyboard-fire", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, segment, 0x2f36},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(key).accepted);
    poll = poll_millennium_dos_f4_keyboard(game, prior, memory);
    assert(poll.accepted && poll.left && poll.x == 161 && poll.effects.effects.size() == 1);
    assert(memory.apply(poll.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x09f0) == 3);
    prior.next_instruction = 0xd3d2; prior.next_target = 0x0ebb;
    auto cursor = advance_millennium_dos_keyboard_cursor_poll(game, prior, memory);
    assert(cursor.accepted && cursor.checkpoint.next_instruction == 0xd3d5);
    assert(memory.apply(cursor.effects).accepted);
    NativeRuntimeEffectBatch repeat{"test-f4-keyboard-repeat-reset", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, segment, 0x09f0},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(repeat).accepted);
    cursor = advance_millennium_dos_keyboard_cursor_poll(game, prior, memory);
    assert(cursor.accepted && cursor.checkpoint.next_instruction == 0x0ecd
        && cursor.checkpoint.next_target == 0x0124);
    assert(memory.apply(cursor.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x07de) == 162);
    // The cursor renderer owns the displayed coordinates.
    assert(memory.read_dos_owned_byte(segment, 0x07da) == 80);
    auto draw_prior = prior;
    draw_prior.next_instruction = 0x0ecd; draw_prior.next_target = 0x0124;
    auto draw_poll = prepare_millennium_dos_keyboard_cursor_draw_poll(game, draw_prior, memory);
    assert(draw_poll.accepted && draw_poll.x == 162 && draw_poll.effects.effects.size() == 1);
    assert(memory.apply(draw_poll.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x09f0) == 3);
    assert(memory.read_dos_owned_byte(segment, 0x07da) == 80);
    // With repeat cleared, keypad 5 contributes the source mask's fire bit.
    NativeRuntimeEffectBatch keypad{"test-f4-keyboard-keypad-fire", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, segment, 0x09f0},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0},
        {2, {NativeRuntimeAddressSpace::dos_segmented, segment, 0x2f36},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(keypad).accepted);
    auto f4_prior = prior;
    f4_prior.next_instruction = 0x760f; f4_prior.next_target = 0xba77;
    const auto fire = poll_millennium_dos_f4_keyboard(game, f4_prior, memory);
    assert(fire.accepted && fire.left);
    draw_prior.next_target = 0;
    assert(!prepare_millennium_dos_keyboard_cursor_draw_poll(game, draw_prior, memory).accepted);
    prior.next_target = 0;
    assert(!poll_millennium_dos_f4_keyboard(game, prior, memory).accepted);
}
