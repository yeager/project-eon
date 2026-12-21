#include "engine/millennium_dos_selector_three_clock.hpp"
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
    setup = {"selector-three-cursor-boundary", true, {}}; put(0xda09, 1);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_selector_three_clock(game, prior, memory).accepted);
}
