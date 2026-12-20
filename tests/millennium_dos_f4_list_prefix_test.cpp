#include "engine/millennium_dos_f4_list_prefix.hpp"
#include "engine/millennium_dos_f4_list_navigation.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <cassert>

void test_millennium_dos_f4_list_prefix(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-list-source", true, {}};
    const auto put = [&](std::uint16_t offset, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9dd5U, 0x5bU}, {0xba64U, 8U},
             {0x2818U, 4U}, {0x97b6U, 12U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda13, 7);
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_f4_list_prefix(game, memory, segment, 0x9dd5, 0xba6b).accepted);
    const auto prefix = prepare_millennium_dos_f4_list_prefix(game, memory, segment, 0x9dd5, 0xba6c);
    assert(prefix.accepted && prefix.next_instruction == 0x9e30 && prefix.next_target == 0x05f7);
    assert(prefix.si == 0x7c12 && prefix.saved_ax == 0x0705 && prefix.list == 0x2aa6 && prefix.count == 38);
    assert(memory.apply(prefix.effects).accepted);
    const auto read = [&](std::uint16_t offset) { return memory.read_dos_owned_byte(segment, offset); };
    assert(read(0x9726) == 7 && read(0x972a) == 0xa6 && read(0x972e) == 38);
    assert(read(0x9758) == 8 && read(0x9760) == 13 && read(0x7c13) == 5 && read(0x7c14) == 7);
    assert(read(0x9ccf) == 8 && read(0x9cd0) == 21 && read(0x7c16) == 15);
    setup = {"test-f4-list-navigation-source", true, {}};
    for (const auto& [start, count] : {std::pair{0xa0d6U, 0x6eU}, {0xba77U, 0x0eU}, {0x2aa6U, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda1e, 9); put(0x9726, 0);
    put(0x07da, 32); put(0x07db, 0); put(0x07dc, 64); put(0x07dd, 0);
    assert(memory.apply(setup).accepted);
    const auto first = navigate_millennium_dos_f4_list(game, memory, segment, 0xa0d6, 0xba82);
    assert(first.accepted && first.draw_clear && first.selected == 1 && first.draw_record == 8);
    assert(memory.apply(first.effects).accepted);
    const auto clear = begin_millennium_dos_f4_navigation_draw(game, memory, segment, first);
    assert(clear && clear->target == 0x0666 && clear->argument == 0x2f && clear->return_instruction == 0xa13b);
    assert(!advance_millennium_dos_f4_navigation_draw(*clear, 0x0666, 0xa13a));
    const auto highlight = advance_millennium_dos_f4_navigation_draw(*clear, 0x0666, 0xa13b);
    assert(highlight && highlight->target == 0x0666 && highlight->argument == 8
        && highlight->return_instruction == 0xa143);
    const auto drawn = advance_millennium_dos_f4_navigation_draw(*highlight, 0x0666, 0xa143);
    assert(drawn && drawn->target == 0);
    const auto same = navigate_millennium_dos_f4_list(game, memory, segment, 0xa0d6, 0xba82);
    assert(same.accepted && !same.draw_clear && same.selected == 1 && same.effects.effects.empty());
    setup = {"test-f4-list-navigation-outside", true, {}};
    put(0x07da, 16); put(0x07dc, 56);
    assert(memory.apply(setup).accepted);
    const auto outside = navigate_millennium_dos_f4_list(game, memory, segment, 0xa0d6, 0xba82);
    assert(outside.accepted && !outside.draw_clear && outside.selected == 1);
    setup = {"test-f4-list-navigation-clear", true, {}};
    put(0x07da, 0x40); put(0x07db, 1); put(0x07dc, 64);
    assert(memory.apply(setup).accepted);
    const auto deselect = navigate_millennium_dos_f4_list(game, memory, segment, 0xa0d6, 0xba82);
    assert(deselect.accepted && deselect.draw_clear && deselect.selected == 0 && memory.apply(deselect.effects).accepted);
    const auto clear_only = begin_millennium_dos_f4_navigation_draw(game, memory, segment, deselect);
    assert(clear_only);
    const auto cleared = advance_millennium_dos_f4_navigation_draw(*clear_only, 0x0666, 0xa13b);
    assert(cleared && cleared->target == 0);
    setup = {"test-f4-list-navigation-overflow", true, {}};
    put(0x07da, 16); put(0x07db, 0); put(0x07dc, 64);
    assert(memory.apply(setup).accepted);
    assert(!navigate_millennium_dos_f4_list(game, memory, segment, 0xa0d6, 0xba82).accepted);
    setup = {"test-f4-cancel-source", true, {}};
    for (const auto& [start, count] : {std::pair{0xba77U, 0x55U}, {0x09faU, 0x51U},
             {0x0666U, 28U}, {0x05f7U, 27U}, {0x9ebcU, 0x12U}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda13, 7); put(0xda1e, 9); put(0x0121, 0); put(0xd0c7, 0); put(0xd0c8, 0);
    put(0x07f9, 0); put(0x07d9, 1); put(0x07d8, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = segment;
    sequence.next_instruction = 0x760f; sequence.next_target = 0xba77;
    sequence.f4_saved_segment = 0x7000;
    const auto cancel = advance_millennium_dos_f4_list_poll(game, sequence, memory, MillenniumDosMouseState{560, 64, 1});
    assert(cancel.accepted && cancel.checkpoint.f4_cancel_phase == 1 && cancel.checkpoint.next_instruction == 0x9ebf);
    sequence = cancel.checkpoint; sequence.next_instruction = 0x9ec2; sequence.next_target = 0x0b0c;
    const auto video = advance_millennium_dos_map_local_navigation(game, sequence, memory, std::nullopt);
    assert(video.accepted && video.checkpoint.next_instruction == 0x0129 && video.checkpoint.ax == 0x13);
    setup = {"test-f4-cancel-no-video", true, {}}; put(0x0121, 1);
    assert(memory.apply(setup).accepted);
    const auto direct = advance_millennium_dos_map_local_navigation(game, sequence, memory, std::nullopt);
    assert(direct.accepted && direct.checkpoint.next_instruction == 0xbaba && direct.checkpoint.next_target == 0x4bf7);
    NativeRuntimeEffectBatch corrupt{"test-f4-list-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, segment, 0x97b6},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(corrupt).accepted);
    assert(!prepare_millennium_dos_f4_list_prefix(game, memory, segment, 0x9dd5, 0xba6c).accepted);
}
