#include "engine/millennium_dos_research_status_sprite_geometry.hpp"

#include <cassert>

inline void test_millennium_dos_research_status_sprite(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-status-sprite-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x801fU, 0x12bU}, {0x7c68U, 0xaaU},
             {0x5a9cU, 0x21U}, {0x591aU, 4U}, {0x5b04U, 0x0bU}, {0x44a6U, 3U},
             {0x5b4eU, 0x4bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, W::byte, game[start - 0x100U + i]);
    put(0xda20, W::word, 0x12cc); put(0x1302, W::word, 0x1d);
    put(0x1300, W::word, 0); put(0x1308, W::word, 0); put(0x12dc, W::word, 7);
    put(0xda05, W::byte, 4); put(0x4362, W::word, 34); put(0x4364, W::word, 87);
    put(0x434c, W::word, 0); put(0x434e, W::word, 0x5000);
    put(0x283c, W::word, 1); put(0x7bfa, W::word, 2);
    put(0x1306, W::byte, 0); put(0x55ae, W::byte, 0); put(0x105c, W::word, 180);
    put(0x4109, W::word, 3);
    put(0x55ac, W::word, 3);
    assert(memory.apply(setup).accepted);
    const auto body = advance_millennium_dos_research_panel_body(game, memory, cs, 0x06e2, 0x80c1, 0);
    assert(body.accepted && body.target == 0x0666);
    const auto color = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x8118, 0x121);
    assert(color.accepted);
    // The branch above may initialize the empty slot. Test the saved AX at $810b independently.
    // The nonzero branch cannot return before the GX/display service.
    const auto status = advance_millennium_dos_research_panel_body(game, memory, cs, 0x5a9c, 0x810b, 2);
    assert(!status.accepted);
    assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x5a9c, 0x810b, 3).accepted);
    MillenniumDosResearchPanelCheckpoint panel{MillenniumDosResearchPanelPhase::body, cs, 1,
        {0x5a9c, 2, 0x810b, 0, 0, 1, memory.revision()}};
    const auto plan = plan_millennium_dos_research_status_sprite(game, memory, panel);
    assert(plan.accepted && plan.selector == 2 && plan.table_offset == 0x591a
        && plan.index.index == 0x7e && plan.index.scaled_offset == 0x2f4);
    ++panel.request.generation;
    assert(!plan_millennium_dos_research_status_sprite(game, memory, panel).accepted);
    MillenniumDosPostGxRecordRenderCheckpoint rendered;
    rendered.generation = 1; rendered.game_segment = cs; rendered.index = 0x7e;
    rendered.next_address = 0x5b08; rendered.width = 33; rendered.height = 240;
    assert(admit_millennium_dos_research_status_sprite_render(plan, rendered));
    rendered.width = 34; rendered.height = 87; rendered.decoded_segment = 0x6000;
    rendered.planar_segment = 0x5000; rendered.plane_stride = 34 * 22;
    rendered.research_status = true;
    auto display = prepare_millennium_dos_research_status_display(game, memory, plan, rendered);
    assert(display.accepted && display.checkpoint.research_status && display.effects.effects.size() == 4);
    auto staged = memory;
    assert(staged.apply(display.effects).accepted);
    assert(staged.read_dos_owned_byte(cs, 0x435c) == 176);
    assert(staged.read_dos_owned_byte(cs, 0x435a) == 101);
    auto bad_render = rendered; ++bad_render.height;
    assert(!prepare_millennium_dos_research_status_display(game, memory, plan, bad_render).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.ax = 2;
    sequence.map_navigation = true; sequence.map_research_panel = true;
    sequence.next_instruction = 0x810b; sequence.next_target = 0x5a9c;
    MillenniumDosPostGxEgaReturnCheckpoint returned;
    returned.generation = 1; returned.game_segment = cs; returned.ax = 3;
    returned.previous_value = 3;
    returned.next_instruction = 0x5b94;
    auto finished = finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned);
    assert(finished.accepted && finished.checkpoint.next_instruction == 0x8142);
    NativeRuntimeEffectBatch comparison_mode{"research-comparison-mode", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x4109}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 3}}};
    assert(memory.apply(comparison_mode).accepted);
    returned.value_changed = true; returned.next_instruction = 0xd52c; returned.ax = 3; returned.previous_value = 1;
    assert(!finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned).accepted);
    MillenniumDosPostGxFinalVideoReturnCheckpoint video;
    video.generation = 1; video.game_segment = cs; video.returned_ax = 0x34;
    assert(finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned, &video).accepted);
    ++video.generation;
    assert(!finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned, &video).accepted);
    rendered.mcga = true;
    MillenniumDosPostGxMcgaCopy copy;
    copy.generation = 1; copy.game_segment = cs; copy.driver_segment = 0x5800; copy.return_ip = 0x5b85;
    returned.value_changed = false; returned.previous_value = 3; returned.next_instruction = 0x5b94;
    assert(!finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned).accepted);
    assert(finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned, nullptr, &copy).accepted);
    returned.value_changed = true; returned.previous_value = 1; returned.next_instruction = 0xd52c;
    video.generation = 1; video.driver_segment = 0x5800; video.returned_ax = 0x100;
    MillenniumDosPostGxMcgaVideoWorkspace workspace;
    workspace.generation = 1; workspace.game_segment = cs; workspace.driver_segment = 0x5800;
    workspace.next_address = 0xd52b;
    assert(!finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned, &video, &copy).accepted);
    assert(finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned, &video, &copy, &workspace).accepted);
    ++workspace.driver_segment;
    assert(!finish_millennium_dos_research_status_display(game, memory, sequence, rendered, returned, &video, &copy, &workspace).accepted);
    for (unsigned index = 0x7d; index <= 0x89; ++index) {
        const auto g = millennium_dos_research_status_sprite_geometry(index);
        assert(g && g->plane_stride() && g->row_bytes());
    }
    ++rendered.index;
    assert(!admit_millennium_dos_research_status_sprite_render(plan, rendered));
}
