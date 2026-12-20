#include "engine/millennium_dos_f5_bulletin_prefix.hpp"
#include "engine/millennium_dos_f5_bulletin_wait.hpp"
#include "engine/millennium_dos_f5_bulletin_map_wait.hpp"

#include <cassert>

void test_millennium_dos_f5_bulletin_panel(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f5-panel-source", true, {}};
    const auto put = [&](std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xbe28U, 0x10U}, {0xbeafU, 0x18U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda42, 0x80); put(0xda05, 4); put(0x0121, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = segment; sequence.map_navigation = true;
    sequence.map_function_five = true; sequence.next_instruction = 0xbe2b; sequence.next_target = 0xbeaf;
    auto result = advance_millennium_dos_f5_bulletin_panel(game, sequence, memory);
    assert(result.accepted && result.effects.effects.empty() && result.checkpoint.next_instruction == 0xbe31
        && result.checkpoint.next_target == 0x4d2c && result.checkpoint.ax == 0x15);
    setup = {"test-f5-panel-inactive", true, {}}; put(0xda42, 0x12);
    assert(memory.apply(setup).accepted);
    result = advance_millennium_dos_f5_bulletin_panel(game, sequence, memory);
    assert(!result.accepted && result.effects.effects.empty());
    assert(memory.read_dos_owned_byte(segment, 0xda42) == 0x12);
    setup = {"test-f5-panel-no-video", true, {}}; put(0xda42, 0); put(0x0121, 1);
    assert(memory.apply(setup).accepted);
    result = advance_millennium_dos_f5_bulletin_panel(game, sequence, memory);
    assert(!result.accepted && result.effects.effects.empty());
    assert(memory.read_dos_owned_byte(segment, 0xda42) == 0);
    setup = {"test-f5-empty-records", true, {}};
    for (unsigned i = 0; i < 0x73U; ++i)
        put(static_cast<std::uint16_t>(0xbe3cU + i), game[0xbd3cU + i]);
    put(0xdad7, 0);
    for (unsigned i = 0; i < 48; ++i) put(static_cast<std::uint16_t>(0xda46U + i), 0);
    constexpr std::uint16_t bank_segment = 0x6000;
    put(0x0116, 0); put(0x0117, 0x60);
    assert(bank.size() == 12494 && to_hex(sha256(bank))
        == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    for (const auto& [start, count] : {std::pair{0x030cU, 2U}, {0x2aefU, 5U}})
        for (unsigned i = 0; i < count; ++i)
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, bank_segment, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, bank[start + i]});
    assert(memory.apply(setup).accepted);
    sequence.next_instruction = 0xbe3c; sequence.next_target = 0; sequence.ax = 0x15f;
    const auto prompt = begin_millennium_dos_f5_empty_bulletin_prompt(game, sequence, memory);
    assert(prompt.accepted && prompt.checkpoint.f5_bulletin_prompt && prompt.checkpoint.ax == 0x186
        && prompt.checkpoint.helper_segment == bank_segment && prompt.checkpoint.helper_offset == 0x2aef);
    setup = {"test-f5-nonempty-record", true, {}}; put(0xda46, 1);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_f5_empty_bulletin_prompt(game, sequence, memory).accepted);
    setup = {"test-f5-map-wait-source", true, {}};
    for (const auto& [start, count] : {std::pair{0x7597U, 15U}, {0xbeaeU, 1U},
             {0x0b76U, 0x27U}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0x07f9, 0); put(0x07d9, 1);
    assert(memory.apply(setup).accepted);
    using MapPhase = MillenniumDosF5MapWaitPhase;
    sequence.next_instruction = 0xbeae; sequence.next_target = 0;
    auto map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::returned, {});
    assert(map_wait.accepted && map_wait.phase == MapPhase::release && map_wait.instruction == 0x759c);
    sequence.next_instruction = map_wait.instruction; sequence.next_target = map_wait.target;
    map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::release, MillenniumDosMouseState{320, 100, 1});
    assert(map_wait.accepted && map_wait.phase == MapPhase::release);
    map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::release, MillenniumDosMouseState{320, 100, 2});
    assert(map_wait.accepted && map_wait.phase == MapPhase::press);
    map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::press, MillenniumDosMouseState{320, 100, 1});
    assert(map_wait.accepted && map_wait.phase == MapPhase::restore && map_wait.instruction == 0x759f);
    sequence.next_instruction = map_wait.instruction; sequence.next_target = map_wait.target;
    assert(!advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::restore, {}).accepted);
    map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::restore, {}, true);
    assert(map_wait.accepted && map_wait.phase == MapPhase::release_after_restore);
    sequence.next_instruction = map_wait.instruction; sequence.next_target = map_wait.target;
    map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::release_after_restore, MillenniumDosMouseState{320, 100, 2});
    assert(map_wait.accepted && map_wait.phase == MapPhase::release_after_restore);
    map_wait = advance_millennium_dos_f5_map_wait(game, memory, sequence, MapPhase::release_after_restore, MillenniumDosMouseState{320, 100, 0});
    assert(map_wait.accepted && map_wait.phase == MapPhase::complete && map_wait.instruction == 0x75a5);
    setup = {"test-f5-bulletin-wait-source", true, {}};
    for (const auto& [start, count] : {std::pair{0xbf0cU, 0x1fU}, {0x0b76U, 0x27U}, {0x0f05U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0x07f9, 0); put(0x07d8, 0);
    assert(memory.apply(setup).accepted);
    sequence.next_instruction = 0xbf0e; sequence.next_target = 0x0b76;
    auto wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, MillenniumDosMouseState{320, 100, 1}, {});
    assert(wait.accepted && wait.instruction == 0xbf0e && !wait.consume_console_byte);
    wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, MillenniumDosMouseState{320, 100, 0}, {});
    assert(wait.accepted && wait.instruction == 0xbf16 && wait.target == 0x0682 && wait.ax == 0x015e);
    sequence.next_instruction = wait.instruction; sequence.next_target = wait.target; sequence.ax = wait.ax;
    wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, {}, {});
    assert(wait.accepted && wait.instruction == 0xbf19 && wait.target == 0x0f05);
    sequence.next_instruction = wait.instruction; sequence.next_target = wait.target;
    wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, {}, 0x20);
    assert(wait.accepted && wait.consume_console_byte && wait.instruction == 0xbf19);
    wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, {}, {});
    assert(wait.accepted && wait.instruction == 0xbf20);
    sequence.next_instruction = wait.instruction;
    wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, {}, 0x1b);
    assert(wait.accepted && wait.instruction == 0xbf20 && wait.consume_console_byte);
    wait = advance_millennium_dos_f5_bulletin_wait(game, memory, sequence, {}, 0x20);
    assert(wait.accepted && wait.instruction == 0xbf27 && wait.target == 0x4bf7);
    sequence.map_function_five = false;
    assert(!advance_millennium_dos_f5_bulletin_panel(game, sequence, memory).accepted);
}
