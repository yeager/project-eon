#include "engine/millennium_dos_research_panel_host.hpp"
#include "engine/millennium_dos_research_panel_graphics.hpp"
#include "engine/millennium_dos_research_panel_cursor.hpp"
#include "engine/millennium_dos_research_panel_map_wait.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>

// Original-media execution from the bounded $80ae text call through the
// numeric fields and status labels. Earlier GX/audio services are not faked.
void test_millennium_dos_research_panel_host(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x5000, ds = 0x6000, vs = 0x7000;
    constexpr std::uint64_t generation = 1;
    MillenniumDosVideoDriverEonCheckpoint video;
    video.provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    video.driver_kind = MillenniumDosVideoDriverKind::ega640;
    video.load_segment = video.vector_segment = 0x2300;
    video.admitted_byte_count = video_driver.size();
    video.exact_leaf_hash_admitted = video.driver_bytes_loaded = video.eon_owned_vector_installed = true;
    video.video_mode_request.mode = 0x0e; video.video_mode_request.width = 640; video.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(video_driver, video.provenance,
        video.driver_kind, generation, 0x2300);
    MillenniumDosVirtualVgaEonCompatibilityService vga(generation,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(vga.execute_function_zero(video_driver, title, video, pending.checkpoint()).accepted);
    assert(vga.execute_ega_unaligned_bit_mask_write(video_driver, generation, 0x0adc, 0xff).accepted);
    assert(vga.execute_ega_panel_rectangle(video_driver, generation).accepted);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-panel-host-source", true, {}};
    const auto put = [&](NativeRuntimeLocation loc, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, loc, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value));
        byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < game.size(); ++i) byte(cs, 0x100U + i, game[i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(bs, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(ds, i, driver[i]);
    for (unsigned i = 0; i < video_driver.size(); ++i) byte(vs, i, video_driver[i]);
    for (unsigned p = 0; p < 4; ++p) for (unsigned i = 0; i < 16000; ++i)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), i}, 0);
    // Load the original image first. Runtime state below deliberately replaces
    // some image bytes and must be applied in a separate atomic batch.
    assert(memory.apply(setup).accepted);
    setup = {"test-research-panel-host-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs); byte(cs, 0xda05, 4);
    word(0, 0x0244, 0); word(0, 0x0246, vs); word(cs, 0x0107, 0xa000);
    word(cs, 0x010a, 0); word(cs, 0x010c, 0x8000);
    word(cs, 0x4d28, 7); word(cs, 0x4d2a, 15); word(cs, 0x105c, 180);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x668); word(ds, 0x68a, 0x798);
    word(cs, 0xda20, 0x12cc); byte(cs, 0xda13, 0); byte(cs, 0x07d8, 0); byte(cs, 0x07d9, 1);
    word(cs, 0x1302, 1); word(cs, 0x1300, 0x0201); byte(cs, 0x1306, 0); word(cs, 0x1308, 12);
    byte(cs, 0x7c12, 0x16); word(cs, 0x7c13, 0x1715); byte(cs, 0x7c15, 0x10);
    byte(cs, 0x7c16, 12); byte(cs, 0x7c17, 0); byte(cs, 0x06db, 0);
    assert(memory.apply(setup).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    MillenniumDosResearchPanelCheckpoint gx_panel{MillenniumDosResearchPanelPhase::prefix, cs, generation,
        {0x5b1f, 0x6e, 0x7fb6, 0, 0, generation, memory.revision()}};
    const auto gx = prepare_millennium_dos_research_panel_gx(game, memory, gx_panel);
    assert(gx.accepted && gx.checkpoint.index == 0x6e && gx.checkpoint.scaled_offset == 0x294);
    auto detached = gx_panel; detached.request.argument = 0x6f;
    assert(!prepare_millennium_dos_research_panel_gx(game, memory, detached).accepted);
    MillenniumDosResearchPanelCheckpoint screen_panel{MillenniumDosResearchPanelPhase::body, cs, generation,
        {0x4d2c, 0x13, 0x8032, 0, 0, generation, memory.revision()}};
    MillenniumDosPostGxSequenceCheckpoint screen_host;
    screen_host.generation = generation; screen_host.game_segment = cs; screen_host.status_video_segment = 0xa000;
    const auto screen = service_millennium_dos_research_panel(game, bank, driver, memory, vga,
        screen_panel, screen_host, bs, ds, admitted, std::nullopt, video_driver, vs);
    assert(screen.accepted && screen.transition.checkpoint.request.target == 0x073c);
    const auto staff = execute_millennium_dos_research_panel_text(game, bank, driver, memory, vga,
        cs, bs, ds, 0x128, generation, admitted);
    assert(staff.accepted && staff.memory && staff.vga && staff.placements.size() == 2);
    const auto active_status = execute_millennium_dos_research_panel_text(game, bank, driver, memory, vga,
        cs, bs, ds, 0x120, generation, admitted);
    // $120 invokes $a6 for Production, then draws the Running suffix.
    assert(active_status.accepted && active_status.memory && active_status.vga
        && active_status.placements.size() == 2
        && active_status.placements[0].text.id == "millennium.dos.research.production"
        && active_status.placements[1].text.id == "millennium.dos.research-panel.running");
    MillenniumDosPostGxSequenceCheckpoint host;
    host.generation = generation; host.game_segment = cs; host.status_video_segment = 0xa000;
    const MillenniumDosResearchPanelCheckpoint initial_position{MillenniumDosResearchPanelPhase::prefix,
        cs, generation, {0x05e9, 0x7c12, 0x7ff0, 0, 0, generation, memory.revision()}};
    const auto positioned = service_millennium_dos_research_panel(game, bank, driver, memory, vga,
        initial_position, host, bs, ds, admitted);
    assert(positioned.accepted && positioned.transition.checkpoint.request.target == 0x0666
        && positioned.transition.checkpoint.request.return_instruction == 0x801f);
    {
        // The first real project selects bank index $42 at $801c.
        // The nonempty slot must draw its name before requesting $4d2c.
        assert(positioned.transition.checkpoint.request.argument == 0x42);
        const auto named = service_millennium_dos_research_panel(game, bank, driver,
            *positioned.transition.memory, *positioned.vga, positioned.transition.checkpoint,
            host, bs, ds, admitted);
        assert(named.accepted && named.transition.checkpoint.request.target == 0x4d2c
            && named.transition.checkpoint.request.return_instruction == 0x8032
            && named.placements.size() == 1 && !named.debit_animation);
        auto stage = named;
        const auto advance = [&]() {
            return service_millennium_dos_research_panel(game, bank, driver,
                *stage.transition.memory, *stage.vga, stage.transition.checkpoint,
                host, bs, ds, admitted, std::nullopt, video_driver, vs);
        };
        auto screen_step = advance();
        assert(screen_step.accepted && screen_step.transition.checkpoint.request.return_instruction == 0x8038
            && screen_step.transition.checkpoint.request.target == 0x073c);
        stage = std::move(screen_step);
        auto position_step = advance();
        assert(position_step.accepted && position_step.transition.checkpoint.request.return_instruction == 0x803e
            && position_step.transition.checkpoint.request.target == 0x0666);
        stage = std::move(position_step);
        const auto label_step = advance();
        assert(label_step.accepted && label_step.transition.checkpoint.request.return_instruction == 0x8055
            && label_step.transition.checkpoint.request.target == 0x7c68
            && label_step.transition.checkpoint.request.source == 0x2824
            && label_step.transition.checkpoint.request.count == 6 && !label_step.debit_animation);
        // Text returns never charge resources. Only the successful $7c68
        // return may charge the owned type-five record.
        auto resource_memory = *label_step.transition.memory;
        NativeRuntimeEffectBatch resource_state{"test-panel-type-five-resources", true, {}};
        const auto set = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            resource_state.effects.push_back({resource_state.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        set(0x1302, W::word, 0x71); set(0x1306, W::byte, 0);
        for (unsigned i = 0; i < 16; ++i) set(0x130a + 2U * i, W::word, 0xffff);
        assert(resource_memory.apply(resource_state).accepted);
        auto resource_panel = label_step.transition.checkpoint;
        resource_panel.request.source = 0x2894;
        resource_panel.request.memory_revision = resource_memory.revision();
        const auto charged = service_millennium_dos_research_panel(game, bank, driver,
            resource_memory, *label_step.vga, resource_panel, host, bs, ds, admitted);
        assert(charged.accepted && charged.debit_animation && charged.transition.memory);
        assert(charged.transition.checkpoint.request.return_instruction == 0x7fa1
            && charged.transition.memory->read_dos_owned_byte(cs, 0x1306) == 10
            && charged.transition.memory->read_dos_owned_byte(cs, 0x2892) == 10);
    }
    MillenniumDosResearchPanelCheckpoint panel{MillenniumDosResearchPanelPhase::body, cs, generation,
        {0x05e9, 0x7c12, 0x80b1, 0, 0, generation, memory.revision()}};
    unsigned calls = 0, labels = 0;
    while (panel.request.target != 0x0b76 && calls++ < 10) {
        const auto result = service_millennium_dos_research_panel(game, bank, driver, memory, vga,
            panel, host, bs, ds, admitted);
        assert(result.accepted && result.transition.memory && result.vga);
        labels += static_cast<unsigned>(result.placements.size());
        memory = *result.transition.memory; vga = *result.vga; panel = result.transition.checkpoint;
    }
    assert(panel.request.target == 0x0b76 && calls == 6 && labels == 4);
    const auto boundary = service_millennium_dos_research_panel(game, bank, driver, memory, vga,
        panel, host, bs, ds, admitted);
    assert(!boundary.accepted); // The mouse/keyboard wait remains host-owned.

    // The first panel GX can change $4109 to 2. The nested $d515 return
    // still leaves the $d539 table copy and $20 EGA handler to execute.
    auto changed_memory = memory;
    setup = {"test-research-panel-changed-gx", true, {}};
    word(cs, 0x4109, 2); word(cs, 0x55ac, 2); word(cs, 0xd513, cs);
    word(0, 0x244, 0); word(0, 0x246, 0x2300);
    word(0x2300, 0x60, 0x234); byte(0x2300, 0x234, video_driver[0x234]);
    assert(changed_memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = generation; sequence.game_segment = cs;
    sequence.map_navigation = sequence.map_research_panel = true;
    sequence.next_instruction = 0x7fb6; sequence.next_target = 0x5b1f; sequence.ax = 0x6e;
    MillenniumDosPostGxEgaReturnCheckpoint returned;
    returned.generation = generation; returned.game_segment = cs; returned.ax = 2;
    returned.value_changed = true; returned.next_instruction = 0xd52c;
    MillenniumDosPostGxFinalVideoReturnCheckpoint video_return;
    video_return.generation = generation; video_return.game_segment = cs;
    video_return.driver_segment = 0x2300; video_return.returned_ax = 0x34;
    assert(!finish_millennium_dos_research_panel_live_gx(
        game, changed_memory, sequence, returned, &video_return).accepted);
    const auto changed = finish_millennium_dos_research_panel_live_gx(
        game, changed_memory, sequence, returned, &video_return, video_driver);
    assert(changed.accepted && changed.checkpoint.next_instruction == 0x7fc7);
    assert(changed_memory.apply(changed.effects).accepted);
    assert(changed_memory.read_dos_owned_byte(cs, 0xd4f3) == 2
        && changed_memory.read_dos_owned_byte(cs, 0xd4f5) == 0xf0
        && changed_memory.read_dos_owned_byte(cs, 0xd4f7) == 1);
    returned.ax = 3;
    assert(!finish_millennium_dos_research_panel_live_gx(
        game, changed_memory, sequence, returned, &video_return, video_driver).accepted);

    setup = {"test-research-panel-cursor-state", true, {}};
    byte(cs, 0x07d9, 1); byte(cs, 0x07d8, 0);
    assert(memory.apply(setup).accepted);
    host.eon_owned = true; host.map_navigation = host.map_research_panel = true;
    host.next_instruction = 0x7fd0; host.next_target = 0xbd7;
    host.cx = 0x7fb0;
    {
        // A second click invokes the same callback while the map caller
        // remains active. The original $7fb0 entry still validates its table.
        auto reentry_memory = memory;
        setup = {"test-research-panel-reentry", true, {}};
        byte(cs, 0x75a8, 2); word(cs, 0x75a6, 0x312f);
        byte(cs, 0x75a9, 0xa6); word(cs, 0x75aa, 0x7fb0);
        byte(cs, 0xda1e, 0);
        assert(reentry_memory.apply(setup).accepted);
        auto callback = host;
        callback.next_instruction = 0x76e8; callback.next_target = callback.cx = 0x7fb0;
        const auto reentered = enter_millennium_dos_research_panel(game, reentry_memory, callback);
        assert(reentered.accepted && reentered.checkpoint.map_navigation
            && reentered.checkpoint.next_instruction == 0x7fb6
            && reentered.checkpoint.next_target == 0x5b1f);
        setup = {"test-research-panel-reentry-detached", true, {}};
        byte(cs, 0x75aa, 0);
        assert(reentry_memory.apply(setup).accepted);
        assert(!enter_millennium_dos_research_panel(game, reentry_memory, callback).accepted);
    }
    const auto cursor = finish_millennium_dos_research_panel_cursor_hide(
        game, host, memory, vga, MillenniumDosMouseState{112, 56, 0});
    assert(cursor.accepted && cursor.memory && cursor.vga
        && cursor.checkpoint.next_instruction == 0x7fd9 && cursor.checkpoint.next_target == 0x4c89);
    auto without_cached_video = host; without_cached_video.status_video_segment = 0;
    const auto resolved = finish_millennium_dos_research_panel_cursor_hide(
        game, without_cached_video, memory, vga, MillenniumDosMouseState{112, 56, 0});
    assert(resolved.accepted && resolved.checkpoint.status_video_segment == 0xa000);
    {
        // The panel calls $bd7 at $7fcd, independently of the map's $76cf path.
        auto panel_memory = memory;
        NativeRuntimeEffectBatch change{"test-panel-caller-source", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x76cf}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint8_t>(game[0x75cf] ^ 1U)}}};
        assert(panel_memory.apply(change).accepted);
        assert(finish_millennium_dos_research_panel_cursor_hide(
            game, host, panel_memory, vga, MillenniumDosMouseState{112, 56, 0}).accepted);
        change.id = "test-panel-caller-detached";
        change.effects[0].location.offset = 0x7fcd;
        change.effects[0].value = static_cast<std::uint8_t>(game[0x7ecd] ^ 1U);
        assert(panel_memory.apply(change).accepted);
        assert(!finish_millennium_dos_research_panel_cursor_hide(
            game, host, panel_memory, vga, MillenniumDosMouseState{112, 56, 0}).accepted);
    }
    auto detached_cursor = host; detached_cursor.next_target = 0xbdf;
    assert(!finish_millennium_dos_research_panel_cursor_hide(
        game, detached_cursor, memory, vga, MillenniumDosMouseState{112, 56, 0}).accepted);
    {
        auto keyboard_memory = memory;
        setup = {"test-research-keyboard-panel-return", true, {}};
        byte(cs, 0x07f9, 1); byte(cs, 0x75a9, 0); byte(cs, 0xda1e, 6);
        assert(keyboard_memory.apply(setup).accepted);
        const auto hidden = finish_millennium_dos_research_panel_cursor_hide(
            game, host, keyboard_memory, vga, std::nullopt);
        assert(hidden.accepted && hidden.memory && hidden.checkpoint.next_instruction == 0x7fd9);
        auto returned = host;
        returned.next_instruction = 0x76ef; returned.next_target = 0;
        const auto dispatched = return_millennium_dos_status_action(game, returned, keyboard_memory);
        assert(dispatched.accepted && dispatched.checkpoint.next_instruction == 0xd3d8
            && !dispatched.checkpoint.map_research_panel && !dispatched.checkpoint.map_navigation);
        setup = {"test-research-panel-return-active", true, {}};
        byte(cs, 0x75a9, 0x40);
        assert(keyboard_memory.apply(setup).accepted);
        assert(!return_millennium_dos_status_action(game, returned, keyboard_memory).accepted);
    }
    {
        auto returned_memory = memory;
        setup = {"test-research-map-return-stale-pointer", true, {}};
        byte(cs, 0x75a9, 0); word(cs, 0x75aa, 0x9d19);
        byte(cs, 0x07f9, 0); byte(cs, 0xda1e, 0);
        assert(returned_memory.apply(setup).accepted);
        auto waiting = host; waiting.next_instruction = 0x76e9; waiting.next_target = 0x0b76;
        const auto held = advance_millennium_dos_research_panel_map_wait(
            game, waiting, returned_memory, MillenniumDosMouseState{112, 56, 1});
        assert(held.accepted && held.checkpoint.next_instruction == 0x76e9);
        const auto released = advance_millennium_dos_research_panel_map_wait(
            game, waiting, returned_memory, MillenniumDosMouseState{112, 56, 0});
        assert(released.accepted && released.checkpoint.next_instruction == 0x76ec);
        auto cursor_return = released.checkpoint;
        cursor_return.next_instruction = 0x76ef; cursor_return.next_target = 0;
        const auto dispatched = return_millennium_dos_status_action(game, cursor_return, returned_memory);
        assert(dispatched.accepted && dispatched.checkpoint.next_instruction == 0xd3d8
            && !dispatched.checkpoint.map_research_panel);
        setup = {"test-research-map-return-active-action", true, {}};
        byte(cs, 0x75a9, 0x40);
        assert(returned_memory.apply(setup).accepted);
        assert(!advance_millennium_dos_research_panel_map_wait(
            game, waiting, returned_memory, MillenniumDosMouseState{112, 56, 0}).accepted);
    }
}
