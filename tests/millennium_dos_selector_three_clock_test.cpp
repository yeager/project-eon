#include "engine/millennium_dos_selector_three_clock.hpp"
#include "engine/millennium_dos_selector_three_base_sound.hpp"
#include "engine/millennium_dos_selector_three_cursor.hpp"
#include <cassert>

void test_millennium_dos_selector_three_clock(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"selector-three-clock-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    assert(game.size() == 54391 && to_hex(sha256(game))
        == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    for (unsigned i = 0; i < 65536; ++i)
        put(i, i >= 0x100 && i - 0x100 < game.size() ? game[i - 0x100] : 0);
    assert(memory.apply(setup).accepted);
    setup = {"selector-three-clock-fixture", true, {}};
    put(0xda1d, 3); put(0xda09, 0); word(0xda20, 0x4567); put(0xda26, 1);
    word(0x27c4, 0x12cc); word(0x12fa, 0); word(0x1302, 0); word(0xdb44, 0);
    put(0x12cc + 0x2b, 0); word(0x12cc + 0x0c, 0x0080);
    put(0x12cc + 0x0e, 0); put(0x12cc + 9, 0); word(0x12cc + 0x10, 100);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.status_update_dispatch = true; prior.next_instruction = 0x7b89; prior.next_target = 0x6bc2;
    const auto clock = advance_millennium_dos_selector_three_clock(game, prior, memory);
    assert(clock.accepted && clock.memory && clock.saved_da20 == 0x4567);
    assert(clock.boundary == MillenniumDosSelectorThreeClockBoundary::status_position);
    assert(clock.checkpoint.next_instruction == 0x7b8f && clock.checkpoint.next_target == 0xa144);
    assert(clock.memory->read_dos_owned_byte(cs, 0x86b4) == 24);
    assert(clock.memory->read_dos_owned_byte(cs, 0xda20) == 0x67);
    assert(clock.memory->read_dos_owned_byte(cs, 0x12cc + 0x10) == 112);
    assert(clock.memory->read_dos_owned_byte(cs, 0xda35) == 112);
    auto invalid = prior; invalid.next_target = 0;
    assert(!advance_millennium_dos_selector_three_clock(game, invalid, memory).accepted);
    setup = {"selector-three-first-completion", true, {}};
    word(0x12fa, 0x1d); put(0x2838 + 7, 99); put(0x2838 + 0x18, 128); put(0x2838 + 0x19, 0);
    assert(memory.apply(setup).accepted);
    const auto first = advance_millennium_dos_selector_three_clock(game, prior, memory);
    assert(first.accepted && first.boundary == MillenniumDosSelectorThreeClockBoundary::first_research_sound);
    assert(first.checkpoint.next_instruction == 0x8823 && first.checkpoint.next_target == 0xbcf4);
    assert(first.memory->read_dos_owned_byte(cs, 0x2838 + 7) == 99);
    setup = {"selector-three-second-completion", true, {}};
    word(0x12fa, 0); word(0x1302, 0x1d); put(0x1300, 0); put(0x1301, 0);
    put(0x2838 + 6, 99);
    assert(memory.apply(setup).accepted);
    const auto second = advance_millennium_dos_selector_three_clock(game, prior, memory);
    assert(second.accepted && second.boundary == MillenniumDosSelectorThreeClockBoundary::second_research_dispatch);
    assert(second.memory->read_dos_owned_byte(cs, 0x2838 + 6) == 100);
    assert(second.memory->read_dos_owned_byte(cs, 0x1306) == 100);
    {
        auto base = memory;
        setup = {"selector-three-base-pending", true, {}};
        word(0x12fa, 0); word(0x1302, 0); word(0xdb44, 2);
        word(0x0116, 0xb000); put(0xdad7, 0); put(0xda41, 0);
        for (unsigned i = 0; i < 0x2a; ++i) put(0xda6fU + i, static_cast<std::uint8_t>(i + 1U));
        for (unsigned i = 0; i < 2; ++i)
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, 0xb000, 4U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(i ? 0x12 : 0x34)});
        assert(base.apply(setup).accepted);
        auto boundary = advance_millennium_dos_selector_three_clock(game, prior, base);
        assert(boundary.accepted && boundary.memory
            && boundary.boundary == MillenniumDosSelectorThreeClockBoundary::base_sound);
        const auto sound = finish_millennium_dos_selector_three_base_sound(game, boundary.checkpoint, *boundary.memory);
        assert(sound.accepted && sound.checkpoint.next_instruction == 0x7b8f
            && sound.checkpoint.next_target == 0xa144 && boundary.memory->apply(sound.effects).accepted);
        const auto read = [&](std::uint16_t at) { return boundary.memory->read_dos_owned_byte(cs, at); };
        assert(read(0xdb44) == 0 && read(0xda2e) == 2 && read(0xda46) == 11);
        assert(read(0xda48) == 0x34 && read(0xda49) == 0x12 && read(0xda4a) == 0x5a);
        assert(read(0xda75) == 1 && read(0xdad7) == 1);
        auto detached = boundary.checkpoint; detached.next_target = 0;
        assert(!finish_millennium_dos_selector_three_base_sound(game, detached, *boundary.memory).accepted);
    }
    setup = {"selector-three-cursor-boundary", true, {}}; put(0xda09, 1);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_selector_three_clock(game, prior, memory).accepted);
    {
        auto cursor_memory = memory;
        setup = {"selector-three-cursor-return", true, {}};
        put(0x0eda, 0); put(0x07d8, 0); put(0x07d9, 0);
        word(0xda07, 0x4560); word(0x12fa, 0); word(0x1302, 0);
        assert(cursor_memory.apply(setup).accepted);
        const auto begin = begin_millennium_dos_selector_three_cursor_restore(game, prior, cursor_memory);
        assert(begin.accepted && begin.checkpoint.si == 0x4560 && begin.checkpoint.status_sprite_restore_phase == 1);
        auto returned = begin.checkpoint;
        returned.next_instruction = 0x6bea; returned.next_target = 0x0eea;
        returned.status_sprite_restore_phase = 3;
        returned.si = begin.checkpoint.si;
        returned.status_sprite_restore_si = begin.checkpoint.status_sprite_restore_si;
        const auto restored = finish_millennium_dos_selector_three_cursor_restore(game, returned, cursor_memory);
        assert(restored.accepted && restored.checkpoint.next_instruction == 0x7b8c
            && restored.checkpoint.next_target == 0x86c7 && restored.checkpoint.status_sprite_restore_phase == 4);
        assert(cursor_memory.apply(restored.effects).accepted);
        assert(cursor_memory.read_dos_owned_byte(cs, 0xda09) == 1);
        const auto resumed = advance_millennium_dos_selector_three_clock(game, restored.checkpoint, cursor_memory);
        assert(resumed.accepted && resumed.checkpoint.next_instruction == 0x7b8f
            && !resumed.checkpoint.status_sprite_restore_phase);
        auto detached = restored.checkpoint; detached.status_sprite_restore_phase = 0;
        assert(!advance_millennium_dos_selector_three_clock(game, detached, cursor_memory).accepted);
    }
    {
        // MCGA visible cursor: $0edb saves visibility, $0bd7 restores
        // the saved background, and $0eea redraws at the host position.
        auto cursor = memory;
        setup = {"selector-three-visible-mcga", true, {}};
        put(0xda05, 1); put(0x07d8, 1); put(0x07d9, 1);
        word(0x07da, 12); word(0x07dc, 10); word(0x07e2, 0); word(0x07e4, 624);
        word(0x07e6, 0); word(0x07e8, 184); put(0x07f9, 0);
        for (unsigned i = 0; i < 128; ++i) { put(0x07fa + i, 0x21); put(0x08ea + i, 0x0f); }
        for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
            const unsigned at = (20 + row) * 320U + 15U + col;
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, 0xa000, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 0x42});
        }
        assert(cursor.apply(setup).accepted);
        const auto begin = begin_millennium_dos_selector_three_cursor_restore(game, prior, cursor);
        assert(begin.accepted && cursor.apply(begin.effects).accepted);
        assert(cursor.read_dos_owned_byte(cs, 0x0eda) == 1 && cursor.read_dos_owned_byte(cs, 0x07d8) == 0);
        assert(cursor.read_dos_owned_byte(0xa000, 10U * 320U + 12U) == 0x21);
        auto returned = begin.checkpoint;
        returned.next_instruction = 0x6bea; returned.next_target = 0x0eea;
        returned.status_sprite_restore_phase = 3;
        assert(!finish_millennium_dos_selector_three_cursor_restore(game, returned, cursor).accepted);
        const auto finish = finish_millennium_dos_selector_three_cursor_restore(
            game, returned, cursor, MillenniumDosMouseState{30, 20, 0});
        assert(finish.accepted && cursor.apply(finish.effects).accepted);
        assert(cursor.read_dos_owned_byte(cs, 0x07d8) == 1
            && cursor.read_dos_owned_byte(cs, 0x07fa) == 0x21 // old cursor overlaps new position
            && cursor.read_dos_owned_byte(0xa000, 20U * 320U + 15U) == 0x0f);
    }
}
