#include "engine/millennium_dos_file_panel_list_render.hpp"
#include "engine/millennium_dos_file_panel_session_headers.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>

void test_millennium_dos_file_panel_list_render(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver,
    std::span<const std::uint8_t> original_save) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x5000, ds = 0x6000;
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
    NativeRuntimeEffectBatch setup{"file-list-source", true, {}};
    const auto put = [&](NativeRuntimeLocation loc, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, loc, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value)); byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < game.size(); ++i) byte(cs, 0x100U + i, game[i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(bs, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(ds, i, driver[i]);
    for (unsigned p = 0; p < 4; ++p) for (unsigned i = 0; i < 16000; ++i)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), i}, 0);
    assert(memory.apply(setup).accepted);
    setup = {"file-list-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs); byte(cs, 0xda05, 4);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x668); word(ds, 0x68a, 0x798);
    byte(cs, 0x05c8, 0); byte(cs, 0x06db, 0);
    for (unsigned i = 0; i < 16; ++i)
        byte(cs, 0xc642U + i, i < 4 ? original_save[0x16U + i] : static_cast<std::uint8_t>(i % 4U == 2 ? 2 : 0));
    assert(memory.apply(setup).accepted);
    MillenniumDosSaveSession save(original_save);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = generation; prior.game_segment = cs; prior.map_navigation = true;
    prior.cx = 0x7415; prior.next_instruction = 0xc9e8; prior.si = 0xc640; prior.ax = 2;
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    const auto revision = memory.revision();
    const auto run = [&](const auto& state, std::span<const AdmittedGameText> text) {
        return render_millennium_dos_reference_file_list(save, game, bank, driver, memory, vga, state, bs, ds, text);
    };
    auto invalid = prior; invalid.si = 0xc642;
    assert(!run(invalid, admitted).accepted && !run(prior, {}).accepted);
    auto detached = memory;
    NativeRuntimeEffectBatch damage{"file-list-detached-code", true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06c3}, MemoryTransferElementWidth::byte,
          NativeRuntimeByteOrder::little_endian, 0}}};
    assert(detached.apply(damage).accepted);
    assert(!render_millennium_dos_reference_file_list(save, game, bank, driver, detached, vga,
        prior, bs, ds, admitted).accepted);
    damage = {"file-list-detached-vector", true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, 0, 0x024e}, MemoryTransferElementWidth::word,
          NativeRuntimeByteOrder::little_endian, 0}}};
    detached = memory;
    assert(detached.apply(damage).accepted);
    assert(!render_millennium_dos_reference_file_list(save, game, bank, driver, detached, vga,
        prior, bs, ds, admitted).accepted);
    const auto result = run(prior, admitted);
    assert(result.accepted && result.memory && result.vga && result.placements.size() == 4);
    assert(result.instruction == 0xca37 && result.si == 0xc652 && result.cx == 0);
    assert(result.placements[0].text.id == "millennium.dos.file-panel.may");
    for (unsigned i = 1; i < 4; ++i) assert(result.placements[i].text.id == "millennium.dos.file-panel.invalid-file");
    const auto view = millennium_dos_research_presentation(generation, result.placements);
    assert(view && view->selected_text.size() == 4);
    assert(result.memory->display_revision() > memory.display_revision() && memory.revision() == revision);
    for (const std::uint16_t cx : {0x7511, 0x7519}) {
        auto slot_memory = memory;
        NativeRuntimeEffectBatch state{"file-list-slot-caller-" + std::to_string(cx), true, {}};
        state.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75aa},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, cx});
        state.effects.push_back({2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x6e92},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, cx == 0x7519 ? 1U : 0U});
        assert(slot_memory.apply(state).accepted);
        auto slot_prior = prior; slot_prior.cx = cx;
        const auto redraw = render_millennium_dos_reference_file_list(save, game, bank, driver,
            slot_memory, vga, slot_prior, bs, ds, admitted);
        assert(redraw.accepted && redraw.placements.size() == 4 && redraw.instruction == 0xca37);
        slot_prior.cx = cx == 0x7511 ? 0x7519 : 0x7511;
        assert(!render_millennium_dos_reference_file_list(save, game, bank, driver,
            slot_memory, vga, slot_prior, bs, ds, admitted).accepted);
    }
    auto session_memory = memory;
    MillenniumDosFilePanelSessionHeaders headers{};
    headers[1] = std::array<std::uint8_t, 4>{12, 12, 0x34, 0x12};
    assert(stage_millennium_dos_session_headers(session_memory, cs, headers));
    const auto session_list = render_millennium_dos_reference_file_list(save, game, bank, driver,
        session_memory, vga, prior, bs, ds, admitted, headers);
    assert(session_list.accepted && session_list.placements.size() == 4);
    assert(session_list.placements[1].text.id == "millennium.dos.file-panel.dec");
    assert(!render_millennium_dos_reference_file_list(save, game, bank, driver,
        session_memory, vga, prior, bs, ds, admitted).accepted);
}
