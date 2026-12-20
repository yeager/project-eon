#include "engine/millennium_dos_research_completed_list.hpp"
#include "engine/millennium_dos_research_completed_list_draw.hpp"
#include "engine/millennium_dos_completed_outline_prefix.hpp"

#include <cassert>

void test_millennium_dos_research_completed_list(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-completed-list-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9cddU, 0xeeU}, {0x76d7U, 0x19U},
             {0x9cd1U, 10U}, {0x7c12U, 1U}, {0x9730U, 8U}, {0x4d33U, 0x30U},
             {0x4e4fU, 0x27U}, {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x0131U, 13U},
             {0x4a4eU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75a9, 0x40); put(0x75aa, 0x19); put(0x75ab, 0x9d);
    put(0xda13, 0); put(0xda1e, 0); put(0x07d8, 0);
    for (unsigned i = 0; i < 23; ++i) {
        const unsigned at = 0x281cU + i * 0x1cU;
        const bool complete = i == 0 || i == 9 || i == 22;
        put(at, static_cast<std::uint8_t>(i));
        put(at + 2U, static_cast<std::uint8_t>(i + 1U)); put(at + 3U, 0);
        put(at + 6U, static_cast<std::uint8_t>(i + 10U));
        put(at + 7U, complete ? 100 : 0);
    }
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_completed_list(game, memory, 1, cs, 0x9d19, 0).accepted);
    const auto begin = begin_millennium_dos_completed_list(game, memory, 1, cs, 0x9d19, 0x76e9);
    assert(begin.accepted && begin.next_instruction == 0x9d22 && begin.next_target == 0x4d2c);
    assert(memory.apply(begin.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x2aa0) == 3);
    assert(memory.read_dos_owned_byte(cs, 0x2aa2) == 0x80);
    assert(memory.read_dos_owned_byte(cs, 0x2aa3) == 0x40);
    assert(memory.read_dos_owned_byte(cs, 0x2aa4) == 0x02);
    MillenniumDosPostGxSequenceCheckpoint outline;
    outline.generation = 1; outline.game_segment = cs; outline.eon_owned = true;
    outline.map_navigation = true; outline.next_instruction = 0x4d33; outline.ax = 0x11;
    const auto color_call = prepare_millennium_dos_completed_outline(game, outline, memory);
    assert(color_call.accepted && color_call.checkpoint.si == 0x4a4e
        && color_call.checkpoint.ax == 1 && color_call.checkpoint.next_instruction == 0x4d53
        && color_call.checkpoint.next_target == 0x06cf);
    outline.ax = 0x13;
    assert(!prepare_millennium_dos_completed_outline(game, outline, memory).accepted);
    const auto list = prepare_millennium_dos_completed_list(game, memory, 1, cs, begin);
    assert(list.accepted && list.next_instruction == 0x9d71 && memory.apply(list.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x9a22) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x9a3e) == 9);
    assert(memory.read_dos_owned_byte(cs, 0x9a5a) == 22);
    assert(memory.read_dos_owned_byte(cs, 0x9a60) == 32);
    auto draw = begin_millennium_dos_completed_list_draw(game, memory, cs, list);
    assert(draw.accepted && draw.cursor.target == 0x05f7 && memory.apply(draw.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 9);
    assert(!advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0666, 0x9da5).accepted);
    for (unsigned i = 0; i < 3; ++i) {
        draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x05f7, 0x9da5);
        assert(draw.accepted && draw.cursor.target == 0x0666);
        assert(draw.cursor.argument == (i == 0 ? 1 : i == 1 ? 10 : 23));
        draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0666, 0x9da9);
        assert(draw.accepted && memory.apply(draw.effects).accepted);
        if (i < 2) assert(memory.read_dos_owned_byte(cs, 0x7c14) == 10 + i);
    }
    assert(draw.cursor.target == 0x0b76 && memory.read_dos_owned_byte(cs, 0xda1e) == 2);
    draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0b76, 0x9dca);
    assert(draw.accepted && draw.cursor.return_instruction == 0x76ec);
    draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0b76, 0x76ec);
    assert(draw.accepted && draw.cursor.target == 0x0bdf);
    draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0bdf, 0x76ef);
    assert(draw.accepted && draw.cursor.phase == MillenniumDosCompletedDrawPhase::complete);
    setup = {"test-completed-list-detached-mask", true, {}};
    put(0x2aa2, 0); put(0xda1e, 0);
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_completed_list(game, memory, 1, cs, begin).accepted);
}
