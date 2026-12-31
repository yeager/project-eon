#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_target_dispatch.hpp"
#include "engine/millennium_dos_map_target_stack.hpp"
#include "engine/millennium_dos_f4_keyboard_poll.hpp"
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
    NativeRuntimeEffectBatch setup{"target-hover-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7610U, 0xbfU}, {0x75c8U, 0x2bU},
             {0x09faU, 0x51U}, {0x0a4bU, 0x98U}, {0xb86eU, 0x18U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0x07f9U, 0U}, {0x07d9U, 1U}, {0xda3aU, 1U},
             {0x75a8U, 0U}, {0x75aeU, 3U}, {0x75acU, 0x6eU}, {0x75adU, 0xb8U},
             {0x75a9U, 0U}, {0x07daU, 0x80U}, {0x07dbU, 0U}, {0x07dcU, 0x7eU},
             {0x07e2U, 0U}, {0x07e3U, 0U}, {0x07e4U, 0x6eU}, {0x07e5U, 2U},
             {0x07e6U, 0U}, {0x07e7U, 0U}, {0x07e8U, 0xffU}, {0x07e9U, 0U}})
        put(at, static_cast<std::uint8_t>(value));
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0x760f; prior.next_target = 0x7610;
    const auto hover = advance_millennium_dos_map_input_idle(*game, prior, memory, MillenniumDosMouseState{0x80, 0x7e, 0});
    assert(hover.accepted && hover.checkpoint.next_instruction == 0x769d);
    assert(memory.apply(hover.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x75aa) == 0x86);
    assert(memory.read_dos_owned_byte(cs, 0x75ab) == 0xb8);
    const auto click = advance_millennium_dos_map_input_idle(*game, prior, memory, MillenniumDosMouseState{0x80, 0x7e, 1});
    assert(click.accepted && click.checkpoint.next_instruction == 0x76dc
        && click.checkpoint.next_target == 0x0bd7 && click.checkpoint.cx == 0xb886);
    // Exercise the existing video request service at the continuation reached
    // after cursor hiding. This fixture supplies the video-enabled branch.
    NativeRuntimeEffectBatch video_setup{"target-video-fixture", true, {}};
    std::map<unsigned, std::uint8_t> video_bytes;
    const auto video_put = [&](unsigned at, std::uint8_t value) {
        video_bytes[at] = value;
    };
    for (const auto& [start, count] : {std::pair{0x76dfU, 10U}, {0xd104U, 0x24U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}, {0xd3ccU, 3U}, {0x0ea4U, 0x16U},
             {0x0ae3U, 0x1aU}, {0x0ef7U, 9U}, {0x0bdfU, 0x72U}, {0x09faU, 0x12U},
             {0x0a0cU, 0xd7U}, {0x04efU, 0x2aU}, {0x0caaU, 10U}, {0x0d68U, 0xc1U},
             {0x76cfU, 0x20U}, {0x0bd7U, 8U}, {0xb86eU, 0x20U}})
        for (unsigned i = 0; i < count; ++i) video_put(start + i, (*game)[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0x0120U, 1U}, {0x0121U, 1U},
             {0x07d8U, 1U}, {0xd0c7U, 0U}, {0xd0c8U, 0U}, {0xda05U, 1U},
             {0x07d9U, 1U}, {0x0107U, 0U}, {0x0108U, 0xa0U},
             {0x07daU, 0x80U}, {0x07dbU, 0U}, {0x07dcU, 0x7eU}, {0x07ddU, 0U},
             {0xda13U, 1U}, {0xda1eU, 0U}})
        video_put(at, static_cast<std::uint8_t>(value));
    for (unsigned i = 0; i < 128; ++i) video_put(0x07faU + i, static_cast<std::uint8_t>(i));
    for (const auto& [at, value] : video_bytes)
        video_setup.effects.push_back({video_setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    assert(memory.apply(video_setup).accepted);
    auto clicked = click.checkpoint;
    clicked.status_video_segment = 0xa000;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x13;
    NativeRuntimeEffectBatch stack{"target-dispatch-stack", true, {}};
    for (const auto& [at, value] : {std::pair{0x100U, 0x76dfU}, {0x102U, 0xb886U}, {0x104U, 0x76e9U}})
        stack.effects.push_back({stack.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x6000, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    assert(memory.apply(stack).accepted);
    auto transaction_memory = memory;
    auto transaction_prior = prior;
    transaction_prior.status_video_segment = 0xa000;
    const auto revision = transaction_memory.revision();
    assert(!dispatch_millennium_dos_target_click(*game, transaction_prior, transaction_memory, vga,
        {0x80, 0x7e, 1}, 0x6000, 0x102).accepted);
    assert(transaction_memory.revision() == revision);
    auto bad_vga = vga; bad_vga.function_zero_complete = false;
    assert(!dispatch_millennium_dos_target_click(*game, transaction_prior, transaction_memory, bad_vga,
        {0x80, 0x7e, 1}, 0x6000, 0x100).accepted);
    assert(transaction_memory.revision() == revision);
    const auto dispatch = dispatch_millennium_dos_target_click(*game, transaction_prior, transaction_memory,
        vga, {0x80, 0x7e, 1}, 0x6000, 0x100);
    if (!dispatch.accepted) std::cerr << dispatch.error << '\n';
    assert(dispatch.accepted && dispatch.checkpoint.next_instruction == 0xb88e
        && dispatch.checkpoint.next_target == 0x4bf7 && dispatch.stack_pointer == 0x102);
    assert(transaction_memory.read_dos_owned_byte(0x6000, 0x102) == 0);
    assert(transaction_memory.read_dos_owned_byte(0x6000, 0x103) == 0);
    assert(transaction_memory.read_dos_owned_byte(0x6000, 0x104) == 0xe9);
    assert(transaction_memory.read_dos_owned_byte(cs, 0x07d8) == 0);
    auto frame_memory = memory;
    NativeRuntimeEffectBatch frame_setup{"target-map-frame-fixture", true, {}};
    const auto frame_put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        frame_setup.effects.push_back({frame_setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU}})
        for (unsigned i = 0; i < count; ++i) frame_put(cs, start + i, (*game)[start - 0x100U + i]);
    frame_put(cs, 0xda1e, 0); frame_put(cs, 0x75af, 0x10); frame_put(cs, 0x75b0, 0x76);
    for (unsigned i = 0; i < 10; ++i) frame_put(0x6000, 0x1f6U + i, 0);
    assert(frame_memory.apply(frame_setup).accepted);
    auto caller = transaction_prior;
    caller.next_instruction = 0xd3d5; caller.next_target = 0x7601;
    auto symbolic_memory = frame_memory;
    auto symbolic = MillenniumDosMapTargetStack::begin(*game, caller, symbolic_memory);
    assert(symbolic && symbolic->words().size() == 1 && symbolic->words()[0] == 0xd3d8);
    const auto symbolic_revision = symbolic_memory.revision();
    assert(!symbolic->dispatch_target(*game, symbolic_memory, bad_vga, {0x80, 0x7e, 1}));
    assert(symbolic_memory.revision() == symbolic_revision && symbolic->words().size() == 1);
    assert(symbolic->dispatch_target(*game, symbolic_memory, vga, {0x80, 0x7e, 1}));
    assert(symbolic->checkpoint().next_instruction == 0xb88e && symbolic->checkpoint().next_target == 0x4bf7);
    assert(symbolic->words().size() == 3 && symbolic->words()[0] == 0xd3d8
        && symbolic->words()[1] == 0x76e9 && symbolic->words()[2] == 0);
    assert(!symbolic->dispatch_target(*game, symbolic_memory, vga, {0x80, 0x7e, 1}));
    assert(!MillenniumDosMapTargetStack::begin(*game, transaction_prior, symbolic_memory));
    auto key_memory = frame_memory;
    NativeRuntimeEffectBatch keys{"target-keyboard-fixture", true, {}};
    for (const auto& [at, value] : {std::pair{0x07f9U,1U}, {0x09f0U,1U}, {0x09f1U,0U},
             {0x41aaU,0U}, {0x2f23U,1U}, {0x2f36U,0U}, {0x07deU,0x80U}, {0x07dfU,0U},
             {0x07e0U,0x7eU}, {0x07e1U,0U}})
        keys.effects.push_back({keys.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,cs,at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,value});
    assert(key_memory.apply(keys).accepted);
    auto key_stack = MillenniumDosMapTargetStack::begin(*game, caller, key_memory);
    assert(key_stack && key_stack->dispatch_target(*game, key_memory, vga, {}));
    assert(key_stack->checkpoint().next_instruction == 0xb88e);
    auto show_memory=key_memory;
    NativeRuntimeEffectBatch show_keys{"map-show-keyboard",true,{}};
    const auto show_byte=[&](unsigned at,std::uint8_t value) {
        show_keys.effects.push_back({show_keys.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,cs,at},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,value});
    };
    for (unsigned i=0;i<0x2e;++i) show_byte(0xbdf+i,(*game)[0xadf+i]);
    for (unsigned i=0;i<7;++i) show_byte(0x76ec+i,(*game)[0x75ec+i]);
    show_byte(0x41aa,0);
    for (unsigned i=0;i<13;++i) { show_byte(0x2f31+i,0); show_byte(0x7ec+i,0); }
    assert(show_memory.apply(show_keys).accepted);
    auto show_call=prior;
    show_call.next_instruction=0x76ec; show_call.next_target=0xbdf;
    const auto show_poll=prepare_millennium_dos_keyboard_cursor_draw_poll(*game,show_call,show_memory);
    assert(show_poll.accepted && show_memory.apply(show_poll.effects).accepted);
    const auto map_sp = begin_millennium_dos_map_input_stack(*game, caller, frame_memory, 0x6000, 0x200);
    assert(map_sp && *map_sp == 0x1fe);
    const auto framed = dispatch_millennium_dos_target_map_frame(*game, transaction_prior, frame_memory,
        vga, {0x80, 0x7e, 1}, 0x6000, *map_sp);
    assert(framed.accepted && framed.stack_pointer == 0x1fa);
    assert(frame_memory.read_dos_owned_byte(0x6000, 0x1fa) == 0);
    assert(frame_memory.read_dos_owned_byte(0x6000, 0x1fe) == 0xd8);
    assert(frame_memory.read_dos_owned_byte(0x6000, 0x1ff) == 0xd3);
    const auto hidden_result = draw_millennium_dos_status_cursor(*game, clicked, memory, vga);
    assert(hidden_result.accepted && hidden_result.checkpoint.next_instruction == 0x76e5
        && hidden_result.checkpoint.next_target == 0xd104 && hidden_result.effects.effects.size() == 129);
    assert(memory.apply(hidden_result.effects).accepted);
    assert(memory.read_dos_owned_byte(0xa000, 0x7eU * 320U + 0x80U) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x07d8) == 0);
    const auto hidden = hidden_result.checkpoint;
    const auto video = prepare_millennium_dos_status_video_request(*game, hidden, memory);
    assert(video.accepted && video.checkpoint.next_instruction == 0x76e8
        && video.checkpoint.next_target == 0xb886 && video.checkpoint.cx == 0xb886);
    NativeRuntimeEffectBatch corrupt{"target-video-unknown-selector", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xd0c7}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0x55}}};
    assert(memory.apply(corrupt).accepted);
    assert(!prepare_millennium_dos_status_video_request(*game, hidden, memory).accepted);
}
