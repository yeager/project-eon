#pragma once

#include "engine/millennium_dos_command_queue_list.hpp"
#include <cassert>

#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
inline void test_millennium_dos_command_queue_list(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> video_driver, std::span<const std::uint8_t> sound_driver,
    const eon::MillenniumDosVirtualVgaEonCheckpoint& vga) {
    using namespace eon;
    assert(game.size() == 54391 && bank.size() == 12494);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"list-media", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned seg, unsigned at, unsigned value, W width) {
        setup.effects.push_back({setup.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented, static_cast<std::uint16_t>(seg), at},
            width, NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(value)});
    };
    for (unsigned i=0; i<game.size(); ++i) put(0x4000, 0x100+i, game[i], W::byte);
    for (unsigned i=0; i<bank.size(); ++i) put(0x8000, i, bank[i], W::byte);
    assert(memory.apply(setup).accepted);
    setup={"list-state",true,{}};
    put(0x4000,0x112,4,W::word); put(0x4000,0x114,0x7000,W::word);
    put(0x4000,0x116,0x8000,W::word); put(0x4000,0xda27,2,W::word);
    put(0x4000,0x6e95,2,W::byte); put(0x4000,0x6e93,1,W::byte);
    put(0x4000,0x6e94,1,W::byte); put(0x4000,0x6e98,0,W::byte);
    put(0x4000,0x6f98,0x712a,W::word);
    for (unsigned i=0;i<2;++i) {
        unsigned rec=4+0x50*i;
        put(0x4000,0x6e99+2*i,rec,W::word);
        put(0x7000,rec,6,W::byte); put(0x7000,rec+1,0x1a,W::byte);
        put(0x7000,rec+2,0,W::byte); put(0x7000,rec+3,i?0x47:0x42,W::byte);
        put(0x7000,rec+4,0,W::byte); put(0x7000,rec+0x1a,i?6:2,W::byte);
        put(0x7000,rec+0x0e,8,W::byte);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation=1; prior.game_segment=0x4000; prior.eon_owned=true;
    prior.map_navigation=true; prior.cx=0x6faa; prior.next_instruction=0x7020; prior.next_target=0x7178;
    auto list=plan_millennium_dos_command_queue_list(game,bank,memory,prior);
    assert(list && list->rows.size()==2 && list->rows[0].position==0x0902
        && list->rows[0].colour==10 && list->rows[1].colour==14);
    setup={"list-render-fixture",true,{}};
    for (unsigned i=0; i<driver.size(); ++i) put(0x6000,i,driver[i],W::byte);
    put(0,0x24c,0,W::word); put(0,0x24e,0x6000,W::word); put(0x4000,0xda05,4,W::byte);
    for (unsigned p=0; p<4; ++p) for (unsigned i=0; i<0x4000; ++i)
        setup.effects.push_back({setup.effects.size()+1,
            {NativeRuntimeAddressSpace::ega_planar,static_cast<std::uint16_t>(p),i},
            W::byte,NativeRuntimeByteOrder::little_endian,0});
    assert(memory.apply(setup).accepted);
    std::vector<AdmittedGameText> tokens;
    for (const auto& d: game_text_definitions()) if (d.source_leaf=="2200AD4.BIN")
        tokens.push_back({std::string(d.id),std::string(d.original_text),std::string(d.canonical_english),
            std::string(d.source_leaf),std::string(d.source_sha256),d.source_offset,d.source_size,std::string(d.source_language)});
    const auto rendered=render_millennium_dos_command_queue_list(game,bank,driver,memory,vga,0x6000,prior,tokens);
    assert(rendered.accepted && rendered.memory && rendered.placements.size()==2
        && rendered.checkpoint.next_instruction==0x7020 && rendered.checkpoint.next_target==0);
    const auto tail=finish_millennium_dos_command_queue_panel(game,bank,driver,*rendered.memory,vga,0x6000,
        rendered.checkpoint);
    assert(tail.accepted && tail.memory && tail.checkpoint.next_instruction==0x7028
        && tail.checkpoint.next_target==0x0b76
        && tail.memory->read_dos_owned_byte(0x4000,0xda1e)==8);
    auto live_memory=memory;
    setup={"list-dispatch",true,{}};
    put(0x4000,0xda1e,8,W::byte); put(0x4000,0x75aa,0,W::word);
    put(0x4000,0x07d9,1,W::byte); put(0x4000,0x07f9,0,W::byte);
    assert(live_memory.apply(setup).accepted);
    auto dispatched=prior;
    dispatched.map_navigation=false; dispatched.next_instruction=0x760f; dispatched.next_target=0x7041;
    auto entry=enter_millennium_dos_command_queue_input(game,bank,live_memory,dispatched);
    assert(entry.accepted && entry.checkpoint.next_instruction==0x7041);
    assert(!enter_millennium_dos_command_queue_input(game,bank,live_memory,prior).accepted);
    auto live_hover=advance_millennium_dos_command_queue_input(game,bank,live_memory,entry.checkpoint,
        MillenniumDosMouseState{32,64,0});
    assert(live_hover.accepted && live_hover.checkpoint.next_instruction==0x70a3);
    assert(live_memory.apply(live_hover.effects).accepted);
    assert(live_memory.read_dos_owned_byte(0x4000,0x6e93)==0);
    auto live_select=advance_millennium_dos_command_queue_input(game,bank,live_memory,entry.checkpoint,
        MillenniumDosMouseState{32,64,1});
    assert(live_select.accepted && live_select.checkpoint.next_instruction==0x7125
        && live_select.checkpoint.next_target==0xd0c9);
    auto selection_memory=live_memory;
    setup={"queue-sound-enabled",true,{}};
    put(0x4000,0x0121,1,W::byte); put(0x4000,0x6e93,1,W::byte);
    put(0x4000,0xd0c7,0x0106,W::word);
    assert(selection_memory.apply(setup).accepted);
    const auto sound=return_millennium_dos_command_queue_sound(game,selection_memory,live_select.checkpoint);
    assert(sound.accepted && sound.checkpoint.next_target==0 && sound.effects.effects.empty());
    assert(detail::command_word(selection_memory,0x4000,0xd0c7)==0x0106);
    auto selection_poll=sound.checkpoint;
    selection_poll.next_instruction=0x7041; selection_poll.next_target=0x09fa;
    const auto selection_list=plan_millennium_dos_command_queue_list(game,bank,selection_memory,selection_poll,true);
    assert(selection_list);
    const auto selected=dispatch_millennium_dos_command_queue_selection(game,selection_memory,*selection_list,
        sound.checkpoint);
    assert(selected.accepted && selected.checkpoint.next_instruction==0x7172
        && selected.checkpoint.next_target==0x4bf7);
    setup={"queue-sound-video-boundary",true,{}};
    put(0x4000,0x0121,0,W::byte);
    assert(selection_memory.apply(setup).accepted);
    const auto video_sound=return_millennium_dos_command_queue_sound(game,selection_memory,live_select.checkpoint);
    assert(video_sound.accepted && video_sound.checkpoint.next_instruction==0x0129
        && video_sound.checkpoint.next_target==0x91 && video_sound.checkpoint.ax==0x13
        && video_sound.effects.effects.empty());
    auto invalid_sound=live_select.checkpoint; invalid_sound.ax=1;
    assert(!return_millennium_dos_command_queue_sound(game,selection_memory,invalid_sound).accepted);
    setup={"queue-video-driver",true,{}};
    for (unsigned i=0;i<video_driver.size();++i) put(0x2300,i,video_driver[i],W::byte);
    assert(selection_memory.apply(setup).accepted);
    const auto retrace=advance_millennium_dos_status_video_retrace(game,video_sound.checkpoint,
        selection_memory,video_driver,0x2300,vga);
    assert(retrace.accepted);
    auto stop=retrace.checkpoint;
    stop.ax=0; stop.next_instruction=0xd0fe; stop.next_target=0xcfd4;
    assert(!finish_millennium_dos_command_queue_stop(game,selection_memory,stop,{},0x2400).accepted);
    setup={"queue-sibm-stop",true,{}};
    for (unsigned i=0;i<sound_driver.size();++i) put(0x2400,i,sound_driver[i],W::byte);
    assert(selection_memory.apply(setup).accepted);
    setup={"queue-sibm-inactive",true,{}};
    put(0x2400,0xcd,1,W::byte); put(0x2400,0x71,1,W::byte);
    put(0x2400,0x72,0,W::word); put(0x2400,0x74,0x2500,W::word);
    put(0x2500,0,0,W::byte);
    assert(selection_memory.apply(setup).accepted);
    const auto stopped=finish_millennium_dos_command_queue_stop(game,selection_memory,stop,sound_driver,0x2400);
    assert(stopped.accepted && stopped.checkpoint.next_instruction==0x7125
        && !stopped.checkpoint.next_target && stopped.checkpoint.ax==0x10);
    setup={"queue-sibm-active",true,{}};
    put(0x2500,0,1,W::byte);
    assert(selection_memory.apply(setup).accepted);
    assert(!finish_millennium_dos_command_queue_stop(game,selection_memory,stop,sound_driver,0x2400).accepted);
    auto preview_memory=live_memory;
    setup={"queue-preview-state",true,{}};
    put(0x4000,0x6e93,0,W::byte); put(0x4000,0x05c8,0,W::byte);
    put(0x7000,0x54+0x1a,3,W::byte); put(0x7000,0x54+0x0e,0x3f,W::byte);
    assert(preview_memory.apply(setup).accepted);
    const auto preview_input=advance_millennium_dos_command_queue_input(game,bank,preview_memory,
        entry.checkpoint,MillenniumDosMouseState{32,72,0});
    assert(preview_input.accepted && preview_input.checkpoint.next_instruction==0x70a3
        && preview_memory.apply(preview_input.effects).accepted);
    const auto preview=render_millennium_dos_command_queue_preview(game,bank,driver,preview_memory,vga,0x6000,
        preview_input.checkpoint,tokens);
    assert(preview.accepted && preview.memory && preview.placements.size()==4
        && preview.checkpoint.next_instruction==0x7041);
    assert(!render_millennium_dos_command_queue_preview(game,bank,driver,preview_memory,vga,0x6000,
        preview_input.checkpoint,{}).accepted);
    auto clear_memory=*preview.memory;
    const auto clear_input=advance_millennium_dos_command_queue_input(game,bank,clear_memory,
        preview.checkpoint,MillenniumDosMouseState{0,0,0});
    assert(clear_input.accepted && clear_input.checkpoint.next_instruction==0x7116
        && clear_memory.apply(clear_input.effects).accepted);
    const auto cleared=render_millennium_dos_command_queue_preview(game,bank,driver,clear_memory,vga,0x6000,
        clear_input.checkpoint,tokens);
    assert(cleared.accepted && cleared.memory && cleared.placements.size()==1
        && cleared.placements[0].text.id=="millennium.dos.command-queue.all-done"
        && cleared.checkpoint.next_instruction==0x7041);
    assert(!render_millennium_dos_command_queue_preview(game,bank,driver,clear_memory,vga,0x6000,
        clear_input.checkpoint,{}).accepted);
    auto live_close=advance_millennium_dos_command_queue_input(game,bank,live_memory,entry.checkpoint,
        MillenniumDosMouseState{0,0,2});
    assert(live_close.accepted && live_close.checkpoint.next_instruction==0x702f);
    auto key_memory=live_memory;
    setup={"queue-keyboard-poll",true,{}};
    put(0x4000,0x6e93,1,W::byte); put(0x4000,0x6f98,0x712a,W::word);
    put(0x4000,0x07f9,1,W::byte); put(0x4000,0x09f0,0,W::word);
    put(0x4000,0x07de,32,W::word); put(0x4000,0x07e0,64,W::word);
    put(0x4000,0x07e2,0,W::word); put(0x4000,0x07e4,639,W::word);
    put(0x4000,0x07e6,0,W::word); put(0x4000,0x07e8,199,W::word);
    put(0x4000,0x41aa,0,W::byte); put(0x4000,0x2f23,0,W::byte);
    for (unsigned i=0;i<13;++i) {
        put(0x4000,0x2f31+i,0,W::byte); put(0x4000,0x07ec+i,0,W::byte);
    }
    assert(key_memory.apply(setup).accepted);
    const auto key_hover=advance_millennium_dos_command_queue_input(game,bank,key_memory,entry.checkpoint,{});
    assert(key_hover.accepted && key_hover.checkpoint.next_instruction==0x70a3);
    assert(key_memory.apply(key_hover.effects).accepted);
    setup={"queue-keyboard-fire",true,{}}; put(0x4000,0x2f23,1,W::byte);
    assert(key_memory.apply(setup).accepted);
    const auto key_select=advance_millennium_dos_command_queue_input(game,bank,key_memory,entry.checkpoint,{});
    assert(key_select.accepted && key_select.checkpoint.next_instruction==0x7125);
    auto release_memory=live_memory;
    setup={"queue-keyboard-release",true,{}};
    put(0x4000,0x07f9,1,W::byte); put(0x4000,0x2f23,0,W::byte);
    put(0x4000,0x2f36,1,W::byte);
    assert(release_memory.apply(setup).accepted);
    auto release=live_close.checkpoint;
    release.next_instruction=0x7028; release.next_target=0x0b76;
    assert(millennium_dos_command_queue_fire_held(game,release_memory,release,{})==true);
    release.next_instruction=0x7035;
    assert(millennium_dos_command_queue_fire_held(game,release_memory,release,{})==true);
    setup={"queue-keyboard-released",true,{}}; put(0x4000,0x2f36,0,W::byte);
    assert(release_memory.apply(setup).accepted);
    assert(millennium_dos_command_queue_fire_held(game,release_memory,release,{})==false);
    release.next_target=0x0bdf;
    assert(!millennium_dos_command_queue_fire_held(game,release_memory,release,{}).has_value());
    assert(!advance_millennium_dos_command_queue_input(game,bank,live_memory,entry.checkpoint,
        MillenniumDosMouseState{0,0,4}).accepted);
    auto restore_memory=memory;
    setup={"queue-saved-screen",true,{}};
    put(0x4000,0x0107,0xa000,W::word); put(0x4000,0x010a,0,W::word);
    put(0x4000,0x010c,0x9000,W::word); put(0x4000,0xda05,4,W::byte);
    put(0x4000,0xda1e,8,W::byte); put(0x4000,0x07d8,0,W::byte);
    for (unsigned i=0;i<0xbe00;++i) put(0x9000,i,i&255U,W::byte);
    assert(restore_memory.apply(setup).accepted);
    const auto saved_hash=fingerprint_millennium_dos_secondary_screen(restore_memory,0x9000,0);
    assert(saved_hash);
    const auto restore=restore_millennium_dos_command_queue_screen(game,restore_memory,vga,
        live_close.checkpoint,1,0x9000,0,*saved_hash);
    assert(restore && restore_memory.apply(*restore).accepted);
    assert(!restore_millennium_dos_command_queue_screen(game,restore_memory,vga,
        live_close.checkpoint,1,0x9000,0,"wrong"));
    prior.next_instruction=0x7041; prior.next_target=0x09fa;
    auto hover=poll_millennium_dos_command_queue(*list,memory,{32,64,0});
    assert(hover && hover->action==MillenniumDosCommandQueueInput::Action::preview && hover->index==0);
    auto begin=begin_millennium_dos_command_queue_preview(*list,memory,*hover,prior);
    assert(begin.accepted && memory.apply(begin.effects).accepted);
    auto finish=finish_millennium_dos_command_queue_preview(*list,memory,*hover,begin.checkpoint);
    assert(finish.accepted && memory.apply(finish.effects).accepted);
    auto select=poll_millennium_dos_command_queue(*list,memory,{32,64,1});
    assert(select && select->action==MillenniumDosCommandQueueInput::Action::select);
    auto outside=poll_millennium_dos_command_queue(*list,memory,{0,0,0});
    assert(outside && outside->action==MillenniumDosCommandQueueInput::Action::clear_preview);
    auto close=begin_millennium_dos_command_queue_preview(*list,memory,*outside,finish.checkpoint);
    assert(close.accepted && memory.apply(close.effects).accepted);
    assert(finish_millennium_dos_command_queue_preview(*list,memory,*outside,close.checkpoint).accepted);
    assert(!dispatch_millennium_dos_command_queue_selection(game,memory,*list,prior).accepted);
    prior.next_instruction=0x7125; prior.next_target=0;
    assert(!dispatch_millennium_dos_command_queue_selection(game,memory,*list,prior).accepted);
    setup={"list-select",true,{}}; put(0x4000,0x6e93,1,W::byte); put(0x4000,0x6f98,0x712a,W::word);
    assert(memory.apply(setup).accepted);
    auto chosen=dispatch_millennium_dos_command_queue_selection(game,memory,*list,prior);
    assert(chosen.accepted && chosen.checkpoint.next_instruction==0x7172 && chosen.checkpoint.next_target==0x4bf7);
    assert(memory.apply(chosen.effects).accepted);
    assert(detail::command_word(memory,0x4000,0xda2a)==0x54);
}
