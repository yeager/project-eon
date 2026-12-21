#include "engine/millennium_dos_target_order_map_resume.hpp"
#include "engine/millennium_dos_target_order_redraw.hpp"
#include "engine/millennium_dos_map_target_return.hpp"
#include "engine/millennium_dos_map_target_commit.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>
#include <map>
#include <iostream>
int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"next-map-fixture", true, {}};
    std::map<unsigned, std::uint8_t> bytes;
    const auto put = [&](unsigned at, std::uint8_t value) { bytes[at] = value; };
    for (const auto& [start, count] : {std::pair{0xd3cfU, 0x3dU}, {0x7bcbU, 0x2fU},
        {0xa337U, 0x0aU}, {0xa370U, 7U}, {0xa386U, 9U}, {0x0f05U, 7U},
        {0x0b5bU, 0x0cU}, {0x0ebbU, 0x1fU}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U},
        {0x7601U, 0x0fU}, {0x7610U, 0xbfU}, {0x75afU, 0x44U}, {0xafddU, 3U},
        {0xd3ccU, 3U}, {0x0ea4U, 0x16U}, {0x0ae3U, 0x1aU}, {0x0ef7U, 9U},
        {0x0bd7U, 0x7aU}, {0x04efU, 0x2aU}, {0x0caaU, 10U}, {0x0d68U, 0xc1U},
        {0x76cfU, 0x24U}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U},
        {0xb839U, 0x35U}, {0xb86eU, 0x18U}, {0xb886U, 0x2eU}, {0xb26bU, 0x0dU},
        {0xb26eU, 0x0aU}, {0x0b76U, 0x27U}, {0xae28U, 0x12U},
        {0x76e5U, 0x0eU}, {0xd3ccU, 3U}, {0x0ea4U, 0x16U},
        {0x0ae3U, 0x1aU}, {0x0ef7U, 9U}, {0x0bdfU, 0x72U},
        {0x0a0cU, 0xd7U}, {0x09a2U, 0x40U}})
        for (unsigned i=0;i<count;++i) put(start+i, (*game)[start-0x100U+i]);
    for (const auto& [at, value] : {std::pair{0xda1dU,0U}, {0xda03U,0U}, {0xa1a0U,0U},
        {0xda30U,0U}, {0x40f7U,0U}, {0x40f8U,0U}, {0xda1eU,7U}, {0x07f9U,0U},
        {0x07d9U,1U}, {0x07d8U,1U}, {0x07deU,0x40U}, {0x07dfU,1U},
        {0x07e0U,150U}, {0x07e1U,0U}, {0x07daU,0xa0U}, {0x07dbU,0U},
        {0x07dcU,150U}, {0x07ddU,0U}, {0x07e2U,0U}, {0x07e3U,0U},
        {0x07e4U,0x6eU}, {0x07e5U,2U}, {0x07e6U,0x88U}, {0x07e7U,0U},
        {0x07e8U,0xbcU}, {0x07e9U,0U}, {0xda3aU,0U}, {0x75a8U,0U}, {0x75aeU,0U},
        {0x75aaU,0x86U}, {0x75abU,0xb8U}, {0x75acU,0x6eU}, {0x75adU,0xb8U},
        {0x75aeU,3U}, {0xda13U,1U}, {0xda05U,4U}, {0x0107U,0U}, {0x0108U,0xa0U},
        {0x07d6U,0xeaU}, {0x07d7U,8U}, {0x0120U,1U}, {0x0121U,1U}, {0xd0c7U,0U}, {0xd0c8U,0U}})
        put(at, static_cast<std::uint8_t>(value));
    for (unsigned i=0;i<192;++i) put(0x7faU+i, 0);
    for (const auto& [at,value] : bytes)
        setup.effects.push_back({setup.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation=1; prior.game_segment=cs; prior.eon_owned=true; prior.status_video_segment=0xa000;
    prior.next_instruction=0xd3d8; prior.next_target=0x7bcb;
    auto status = advance_millennium_dos_status_update_idle(*game, prior, memory);
    if (!status.accepted) { std::cerr << status.error << '\n'; return 1; }
    assert(status.checkpoint.next_instruction==0xd3db && status.checkpoint.next_target==0x0f05);
    assert(memory.apply(status.effects).accepted);
    auto key = advance_millennium_dos_console_poll(*game, status.checkpoint, memory, std::nullopt);
    assert(key.accepted && key.checkpoint.next_instruction==0xd3d2);
    auto mouse = advance_millennium_dos_mouse_poll(*game, key.checkpoint, memory, MillenniumDosMouseState{320,150,0});
    if (!mouse.accepted) { std::cerr << mouse.error << '\n'; return 2; }
    assert(mouse.checkpoint.next_instruction==0xd3d5 && mouse.checkpoint.next_target==0x7601);
    if (!mouse.effects.effects.empty()) assert(memory.apply(mouse.effects).accepted);
    auto dispatch = dispatch_millennium_dos_game_state(*game, mouse.checkpoint, memory);
    assert(dispatch.accepted);
    assert(dispatch.checkpoint.next_target==0x7610 && dispatch.checkpoint.ax==0xafdd);
    auto click = advance_millennium_dos_map_input_idle(*game, dispatch.checkpoint, memory, MillenniumDosMouseState{320,150,1});
    if (!click.accepted) { std::cerr << click.error << '\n'; return 3; }
    assert(click.checkpoint.next_instruction==0x76dc && click.checkpoint.next_target==0x0bd7
        && click.checkpoint.cx==0xb886);
    auto stack = MillenniumDosMapTargetStack::begin(*game, mouse.checkpoint, memory);
    assert(stack);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation=1; vga.function_zero_complete=true; vga.current_mode=0x0e;
    vga.ega_mode_register_profile=MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask=(1U<<1U)|(1U<<3U)|(1U<<5U)|(1U<<8U);
    vga.ega_mode_graphics_controller_registers[8]=0xff;
    {
        auto hovered_memory=memory;
        NativeRuntimeEffectBatch fixture{"real-target-hover",true,{}};
        for (const auto& [at,value] : {std::pair{0x75aeU,0U},{0x75acU,0xbfU},{0x75adU,0x2fU},
            {0x75a8U,0U},{0xda3aU,1U},{0x07d8U,0U},{0x07daU,160U},{0x07dbU,0U},
            {0x07dcU,125U},{0x07ddU,0U}})
            fixture.effects.push_back({fixture.effects.size()+1U,
                {NativeRuntimeAddressSpace::dos_segmented,cs,at},MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian,value});
        assert(hovered_memory.apply(fixture).accepted);
        auto preview_caller=prior;
        preview_caller.map_navigation=true; preview_caller.next_instruction=0xb839; preview_caller.next_target=0;
        const auto preview=begin_millennium_dos_target_preview(*game,preview_caller,hovered_memory);
        assert(preview.accepted && hovered_memory.apply(preview.effects).accepted);
        const auto ready=finish_millennium_dos_target_preview(*game,preview.checkpoint,hovered_memory,true);
        assert(ready.accepted && hovered_memory.apply(ready.effects).accepted);
        auto original_stack=MillenniumDosMapTargetStack::begin(*game,mouse.checkpoint,hovered_memory);
        assert(original_stack && !original_stack->checkpoint().map_navigation);
        auto map=original_stack->checkpoint();
        const auto hover=advance_millennium_dos_map_input_idle(*game,map,hovered_memory,MillenniumDosMouseState{160,125,0});
        assert(hover.accepted && hover.checkpoint.next_instruction==0x769d && hovered_memory.apply(hover.effects).accepted);
        assert(hovered_memory.read_dos_owned_byte(cs,0xda13)==0);
        const auto clicked=advance_millennium_dos_map_input_idle(*game,map,hovered_memory,MillenniumDosMouseState{160,125,1});
        if (!clicked.accepted || clicked.checkpoint.cx!=0xb886)
            std::cerr << "Hover target " << std::hex << clicked.checkpoint.cx << " pointer "
                << unsigned(hovered_memory.read_dos_owned_byte(cs,0x75aa).value_or(0)) << ' '
                << unsigned(hovered_memory.read_dos_owned_byte(cs,0x75ab).value_or(0)) << '\n';
        assert(clicked.accepted && clicked.checkpoint.cx==0xb886);
        auto selected=clicked.checkpoint; selected.map_navigation=true;
        const auto hidden=draw_millennium_dos_status_cursor(*game,selected,hovered_memory,vga);
        assert(hidden.accepted);
        if (!hidden.effects.effects.empty()) assert(hovered_memory.apply(hidden.effects).accepted);
        const auto video=prepare_millennium_dos_status_video_request(*game,hidden.checkpoint,hovered_memory);
        assert(video.accepted && validate_millennium_dos_target_callback(*game,video.checkpoint,hovered_memory));
        auto dispatch_memory=hovered_memory;
        assert(original_stack->dispatch_target(*game,dispatch_memory,vga,{160,125,1},&map));
        assert(is_millennium_dos_map_target_commit(map,original_stack->checkpoint()));
        auto detached=hovered_memory;
        NativeRuntimeEffectBatch invalid{"invalid-hover-context",true,{{1,
            {NativeRuntimeAddressSpace::dos_segmented,cs,0xda13},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,2}}};
        assert(detached.apply(invalid).accepted);
        assert(!validate_millennium_dos_target_callback(*game,video.checkpoint,detached));
    }
    auto scratch = memory;
    auto click2 = advance_millennium_dos_map_input_idle(*game, stack->checkpoint(), scratch, MillenniumDosMouseState{320,150,1});
    assert(click2.accepted && scratch.apply(click2.effects).accepted);
    auto hide = draw_millennium_dos_status_cursor(*game, click2.checkpoint, scratch, vga, MillenniumDosMouseState{320,150,1});
    if (!hide.accepted) { std::cerr << "hide " << hide.error << '\n'; return 5; }
    if (!hide.effects.effects.empty()) assert(scratch.apply(hide.effects).accepted);
    auto video = prepare_millennium_dos_status_video_request(*game, hide.checkpoint, scratch);
    if (!video.accepted) { std::cerr << "video " << video.error << '\n'; return 6; }
    assert(validate_millennium_dos_target_callback(*game, video.checkpoint, scratch));
    if (!stack->dispatch_target(*game, memory, vga, {320,150,1})) {
        std::cerr << "Second target callback rejected; da1e="
            << unsigned(memory.read_dos_owned_byte(cs,0xda1e).value_or(0xff)) << '\n';
        return 4;
    }
    assert(stack->checkpoint().next_instruction==0xb88e && stack->checkpoint().next_target==0x4bf7);
    assert(is_millennium_dos_map_target_commit(dispatch.checkpoint, stack->checkpoint()));
    auto detached = stack->checkpoint();
    detached.target_order_map_alias = false;
    assert(!is_millennium_dos_map_target_commit(dispatch.checkpoint, detached));
    auto damaged = memory;
    NativeRuntimeEffectBatch corrupt{"target-map-alias-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75bd}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(damaged.apply(corrupt).accepted);
    assert(!millennium_dos_target_map_alias_owned(*game, stack->checkpoint(), damaged));
    assert(memory.read_dos_owned_byte(cs,0xda1e)==7);
    // The full order renderer is covered separately. Its verified cursor
    // return supplies $b277 to the retained map frame.
    auto returned = stack->checkpoint();
    returned.next_instruction = 0xb277;
    returned.next_target = 0;
    auto resumed = resume_millennium_dos_target_order_map(*game, *stack, returned, memory);
    if (!resumed.accepted) throw std::runtime_error(resumed.error);
    auto held = advance_millennium_dos_target_order_map_release(
        *game, resumed.checkpoint, memory, MillenniumDosMouseState{320,150,1});
    assert(held.accepted && held.checkpoint.next_target == 0x0b76);
    auto released = advance_millennium_dos_target_order_map_release(
        *game, held.checkpoint, memory, MillenniumDosMouseState{320,150,0});
    assert(released.accepted && released.checkpoint.next_instruction == 0x76ec);
    auto shown = draw_millennium_dos_status_cursor(
        *game, released.checkpoint, memory, vga, MillenniumDosMouseState{320,150,0});
    if (!shown.accepted) throw std::runtime_error(shown.error);
    if (!shown.effects.effects.empty()) assert(memory.apply(shown.effects).accepted);
    auto finished = finish_millennium_dos_target_order_map_resume(*game, *stack, shown.checkpoint, memory);
    if (!finished.accepted) throw std::runtime_error(finished.error);
    assert(finished.checkpoint.next_instruction == 0xd3d8 && !finished.checkpoint.map_navigation);
    // $b894 restores the prior hit list; the selected $b886 callback remains
    // in $75aa. A second click must use that selection after the restore.
    NativeRuntimeEffectBatch restored_list{"restored-map-list", true, {}};
    for (const auto& [at,value] : {std::pair{0x75acU,0x34U},{0x75adU,0x12U},{0x75aeU,4U}})
        restored_list.effects.push_back({restored_list.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,cs,at},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,value});
    assert(memory.apply(restored_list).accepted);
    auto status_again = advance_millennium_dos_status_update_idle(*game, finished.checkpoint, memory);
    if (!status_again.accepted) throw std::runtime_error(status_again.error);
    if (!status_again.effects.effects.empty()) assert(memory.apply(status_again.effects).accepted);
    auto key_again = advance_millennium_dos_console_poll(*game, status_again.checkpoint, memory, std::nullopt);
    assert(key_again.accepted);
    auto mouse_again = advance_millennium_dos_mouse_poll(
        *game, key_again.checkpoint, memory, MillenniumDosMouseState{320,150,0});
    assert(mouse_again.accepted);
    if (!mouse_again.effects.effects.empty()) assert(memory.apply(mouse_again.effects).accepted);
    auto dispatch_again = dispatch_millennium_dos_game_state(*game, mouse_again.checkpoint, memory);
    assert(dispatch_again.accepted && dispatch_again.checkpoint.target_order_map_alias);
    auto next_stack = MillenniumDosMapTargetStack::begin(*game, mouse_again.checkpoint, memory);
    assert(next_stack && next_stack->dispatch_target(*game, memory, vga, {320,150,1}));
    assert(next_stack->checkpoint().next_instruction == 0xb88e);
    auto foreign_video = video.checkpoint;
    foreign_video.target_order_map_alias = false;
    assert(!validate_millennium_dos_target_callback(*game, foreign_video, memory));
    auto bad_selection = memory;
    NativeRuntimeEffectBatch corrupt_selection{"bad-map-selection",true,{{1,
        {NativeRuntimeAddressSpace::dos_segmented,cs,0x75aa},MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian,0}}};
    assert(bad_selection.apply(corrupt_selection).accepted);
    assert(!validate_millennium_dos_target_callback(*game, video.checkpoint, bad_selection));
    // The screen and cursor services are independently tested. Supply their
    // caller receipt before exercising the next confirmation and redraw.
    NativeRuntimeEffectBatch second_order{"second-order-receipt", true, {}};
    const auto byte = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        second_order.effects.push_back({second_order.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t segment, unsigned at, std::uint16_t value) {
        byte(segment, at, static_cast<std::uint8_t>(value));
        byte(segment, at+1, static_cast<std::uint8_t>(value >> 8));
    };
    for (const auto& [start, count] : {std::pair{0xb0c0U,0x41U}, {0xae89U,0x37U}, {0xb269U,0x0fU}})
        for (unsigned i=0;i<count;++i) byte(cs,start+i,(*game)[start-0x100U+i]);
    constexpr std::uint16_t pool = 0x6000, object = 0x54;
    word(cs,0x0112,4); word(cs,0x0114,pool); word(cs,0xda2a,object); byte(cs,0xda39,0);
    word(cs,0xada6,9); word(cs,0xada8,0x1234); word(cs,0xadaa,0x5678);
    byte(pool,object,6); byte(pool,object+0x0e,8); byte(pool,object+0x1a,3);
    byte(pool,object+0x1b,0);
    word(cs,0x07e2,0); word(cs,0x07e4,0x26e);
    word(cs,0x07e6,0x88); word(cs,0x07e8,0xbc);
    byte(cs,0x740f,4); word(cs,0x7410,0x1234); byte(cs,0x7412,2);
    assert(memory.apply(second_order).accepted);
    auto cursor_return = next_stack->checkpoint();
    cursor_return.next_instruction=0xb894; cursor_return.next_target=0;
    auto restored = finish_millennium_dos_map_target_return(*game,*next_stack,cursor_return,memory);
    assert(restored.accepted && memory.apply(restored.effects).accepted);
    auto confirmed = finish_millennium_dos_target_confirmation(*game,memory,restored.checkpoint,pool);
    if (!confirmed.accepted) throw std::runtime_error(confirmed.error);
    assert(confirmed.checkpoint.next_instruction == 0xb0fe && memory.apply(confirmed.effects).accepted);
    auto redraw = begin_millennium_dos_target_order_redraw(*game,memory,confirmed.checkpoint);
    if (!redraw.accepted) throw std::runtime_error(redraw.error);
    assert(redraw.checkpoint.next_instruction == 0xaebd && redraw.checkpoint.si == object);
    std::cout << "status -> console -> mouse -> dispatch " << std::hex
        << dispatch.checkpoint.next_target << '\n';
}
