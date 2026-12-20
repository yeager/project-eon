#include "engine/millennium_dos_research_list.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <cassert>

// Exercise the shared return path after a Research panel has restored its
// cursor. All instruction bytes come from the admitted game image.
static void test_research_return_to_map_input(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-map-return-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3cfU, 0x42U}, {0x7601U, 0x0fU},
             {0x7610U, 0xbfU}, {0x75c8U, 0x2bU}, {0x75afU, 2U}, {0x76cfU, 0x21U},
             {0x7bcbU, 0x2fU}, {0xa337U, 0x0aU}, {0xa370U, 7U}, {0xa386U, 9U},
             {0x0f05U, 7U}, {0x0b5bU, 0x0cU}, {0x0ebbU, 0x1fU},
             {0x09faU, 0x51U}, {0x0a4bU, 0x98U}, {0x2fbfU, 80U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0xda1eU, 0U}, {0xda1dU, 0U}, {0xda03U, 0U},
             {0xa1a0U, 0U}, {0xda30U, 0U}, {0x40f7U, 0U}, {0x40f8U, 0U},
             {0x07f9U, 0U}, {0x07d9U, 1U}, {0x07deU, 200U}, {0x07dfU, 0U}, {0x07e0U, 80U}, {0x07e1U, 0U},
             {0x07daU, 100U}, {0x07dbU, 0U}, {0x07dcU, 80U}, {0x07ddU, 0U},
             {0x07e2U, 0U}, {0x07e3U, 0U}, {0x07e4U, 0x80U}, {0x07e5U, 2U},
             {0x07e6U, 0U}, {0x07e7U, 0U}, {0x07e8U, 188U}, {0x07e9U, 0U},
             {0xda3aU, 0U}, {0x75a8U, 0U}, {0x75aeU, 0U}, {0x75a9U, 0U},
             {0x75aaU, 0U}, {0x75abU, 0U}}) put(at, static_cast<std::uint8_t>(value));
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.map_analysis_panel = true; prior.analysis_phase = 12;
    prior.next_instruction = 0x76ef;
    const auto returned = return_millennium_dos_status_action(game, prior, memory);
    assert(returned.accepted && returned.checkpoint.next_instruction == 0xd3d8
        && !returned.checkpoint.map_navigation && !returned.checkpoint.map_analysis_panel);
    const auto update = advance_millennium_dos_status_update_idle(game, returned.checkpoint, memory);
    assert(update.accepted && update.checkpoint.next_instruction == 0xd3db
        && memory.apply(update.effects).accepted);
    const auto console = advance_millennium_dos_console_poll(game, update.checkpoint, memory, std::nullopt);
    assert(console.accepted && console.checkpoint.next_instruction == 0xd3d2);
    const auto mouse = advance_millennium_dos_mouse_poll(
        game, console.checkpoint, memory, MillenniumDosMouseState{200, 80, 0});
    assert(mouse.accepted && mouse.checkpoint.next_instruction == 0xd3d5);
    const auto dispatch = dispatch_millennium_dos_game_state(game, mouse.checkpoint, memory);
    assert(dispatch.accepted && dispatch.checkpoint.next_target == 0x7610);
    const auto input = advance_millennium_dos_map_input_idle(
        game, dispatch.checkpoint, memory, MillenniumDosMouseState{200, 80, 0});
    assert(input.accepted);
}

void test_millennium_dos_research_list(std::span<const std::uint8_t> game) {
    using namespace eon;
    test_research_return_to_map_input(game);
    const auto fallback = millennium_dos_map_high_gx_geometry(0x4a);
    assert(fallback && fallback->x == 1 && fallback->y == 109 && fallback->rows == 72
        && fallback->columns == 120 && !fallback->aligned()
        && fallback->destination() == 8720 && fallback->plane_stride() == 2160);
    const auto fallback_word = [&](unsigned at) {
        return static_cast<unsigned>(game[at - 0x100U])
            | (static_cast<unsigned>(game[at - 0xffU]) << 8U);
    };
    assert(fallback_word(0x55b0U + 6U * 0x4aU) == 1);
    assert(fallback_word(0x55b2U + 6U * 0x4aU) == 109);
    assert(fallback_word(0x55b4U + 6U * 0x4aU) == 0);
    const auto background = millennium_dos_map_high_gx_geometry(0x68);
    assert(background && background->x == 48 && background->y == 43
        && background->rows == 76 && background->columns == 128
        && background->plane_stride() == 2432 && background->destination() == 3452
        && background->aligned());
    const auto descriptor_word = [&](unsigned offset) {
        return static_cast<unsigned>(game[offset - 0x100U])
            | (static_cast<unsigned>(game[offset - 0xffU]) << 8U);
    };
    assert(descriptor_word(0x5820) == 48 && descriptor_word(0x5822) == 43
        && descriptor_word(0x5824) == 0);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-list-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9dd5U, 0xd2U}, {0xba6cU, 11U},
             {0x976eU, 12U}, {0x2800U, 4U}, {0xa0d6U, 0x6eU}, {0x9eceU, 0x38U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda13, 1);
    for (unsigned i = 0; i < 7; ++i) put(0x9730U + i, static_cast<std::uint8_t>(i + 1U));
    for (unsigned i = 0; i < 5; ++i) {
        put(0x281eU + i * 0x1cU, static_cast<std::uint8_t>(0x42U + i));
        put(0x281fU + i * 0x1cU, 0);
        put(0x2823U + i * 0x1cU, static_cast<std::uint8_t>(i * 25U));
    }
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_research_list(game, memory, cs, 0x9dd5, 0).accepted);
    const auto prefix = prepare_millennium_dos_research_list(game, memory, cs, 0x9dd5, 0x4c89);
    assert(prefix.accepted && memory.apply(prefix.effects).accepted);
    auto cursor = prefix.cursor;
    unsigned rows = 0;
    for (unsigned step = 0; step < 11; ++step) {
        const auto next = advance_millennium_dos_research_list_drawing(
            game, memory, cursor, cursor.target, cursor.return_instruction);
        assert(next.accepted);
        if (!next.effects.effects.empty()) assert(memory.apply(next.effects).accepted);
        cursor = next.cursor;
        if (cursor.call == MillenniumDosF4DrawCall::graphics) ++rows;
        if (cursor.call == MillenniumDosF4DrawCall::wait) break;
    }
    assert(rows == 5 && cursor.call == MillenniumDosF4DrawCall::wait);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 1);
    assert(memory.read_dos_owned_byte(cs, 0x7c13) == 7);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 11);
    assert(!advance_millennium_dos_research_list_drawing(game, memory, cursor, 0x0b76, 0x9ea6).accepted);

    setup = {"test-research-list-input", true, {}};
    put(0x07da, 56); put(0x07db, 0); put(0x07dc, 64); put(0x07dd, 0);
    put(0xda20, 0xcc); put(0xda21, 0x12);
    assert(memory.apply(setup).accepted);
    const auto navigation = navigate_millennium_dos_research_list(game, memory, cs, 0xa0d6, 0x9ed5);
    assert(navigation.accepted && navigation.draw_clear && navigation.selected == 2
        && navigation.draw_record == 0x43);
    assert(memory.apply(navigation.effects).accepted);
    const auto selected = select_millennium_dos_research_project(game, memory, cs, 0x9ebc, 0x9edb);
    assert(selected.accepted && selected.next_instruction == 0x7e4d && selected.project == 29
        && selected.progress == 25 && memory.apply(selected.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x12fa) == 29);
    assert(memory.read_dos_owned_byte(cs, 0x12ff) == 25);
    assert(!navigate_millennium_dos_research_list(game, memory, cs, 0xa0d6, 0).accepted);
}
