#include "engine/millennium_dos_research_debit_service.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>

void test_millennium_dos_research_debit_label(std::span<const std::uint8_t> game,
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
    NativeRuntimeEffectBatch setup{"research-debit-label-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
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
    assert(memory.apply(setup).accepted);
    setup = {"research-debit-label-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs);
    word(0, 0x0244, 0); word(0, 0x0246, vs);
    constexpr unsigned project = 1U + 4U * 0x1cU;
    word(cs, 0x1302, project); byte(cs, 0x1306, 10);
    byte(cs, 0x281bU + project, 5); byte(cs, 0x2821U + project, 10);
    byte(cs, 0xda13, 0); byte(cs, 0xda05, 4); byte(cs, 0x07d8, 0);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x668); word(ds, 0x68a, 0x798);
    assert(memory.apply(setup).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    MillenniumDosResearchDebitAnimation animation;
    animation.accepted = true; animation.game_segment = cs; animation.project = project;
    animation.phase = MillenniumDosResearchDebitAnimationPhase::graphic;
    animation.request = {0x0666, 0x12c, 0x7fa1, generation, memory.revision(), 0};
    const auto result = execute_millennium_dos_research_debit_label(game, bank, driver, memory, vga,
        animation, bs, ds, admitted);
    assert(result.accepted && result.memory && result.vga && result.placements.size() == 2);
    assert(result.placements[0].text.id == "millennium.dos.research-panel.stock");
    assert(result.placements[1].text.id == "millennium.dos.research-panel.transfer");
    assert(!execute_millennium_dos_research_debit_label(game, bank, driver, memory, vga,
        animation, bs, ds, {}).accepted);
    const auto serviced = service_millennium_dos_research_debit_animation_request(
        game, bank, driver, video_driver, memory, vga, animation, bs, ds, vs, admitted);
    assert(serviced.accepted && serviced.memory && serviced.vga && serviced.placements.size() == 2
        && serviced.animation.request.target == 0x0124);
    const auto profile = parse_millennium_dos_video_driver(video_driver, MillenniumDosVideoDriverKind::ega640);
    const std::array<MillenniumDosVideoFunction13PortRead, 2> reads{{
        {2, profile.function_thirteen_first_poll_address, 0x03da, 0},
        {3, profile.function_thirteen_second_poll_address, 0x03da, 8}}};
    assert(!service_millennium_dos_research_debit_animation_request(game, bank, driver, video_driver,
        *serviced.memory, *serviced.vga, serviced.animation, bs, ds, vs, admitted).accepted);
    const auto retrace = service_millennium_dos_research_debit_animation_request(
        game, bank, driver, video_driver, *serviced.memory, *serviced.vga, serviced.animation,
        bs, ds, vs, admitted, reads);
    assert(retrace.accepted && retrace.animation.request.retrace_index == 1);
    auto restore = retrace.animation;
    restore.phase = MillenniumDosResearchDebitAnimationPhase::restore;
    auto saved_memory = *retrace.memory;
    NativeRuntimeEffectBatch saved_setup{"research-debit-saved-screen", true, {}};
    const auto saved_byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        saved_setup.effects.push_back({saved_setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    saved_byte(cs, 0x0107, 0); saved_byte(cs, 0x0108, 0xa0);
    saved_byte(cs, 0x010a, 0); saved_byte(cs, 0x010b, 0);
    saved_byte(cs, 0x010c, 0); saved_byte(cs, 0x010d, 0x80);
    for (unsigned i = 0; i < 0xbe00; ++i) saved_byte(0x8000, i, 0);
    assert(saved_memory.apply(saved_setup).accepted);
    const std::vector<std::uint8_t> saved_bytes(0xbe00, 0);
    const auto fingerprint = to_hex(sha256(saved_bytes));
    restore.request = {0x4bf7, 0, 0x7faf, generation, saved_memory.revision(), 90};
    const auto restored = service_millennium_dos_research_debit_animation_request(
        game, bank, driver, video_driver, saved_memory, *retrace.vga, restore, bs, ds, vs,
        admitted, {}, {0x8000, 0}, generation, fingerprint);
    assert(restored.accepted && restored.animation.request.target == 0x863c);
    saved_setup = {"research-debit-corrupt-screen", true, {}};
    saved_byte(0x8000, 42, 1);
    assert(saved_memory.apply(saved_setup).accepted);
    restore.request.memory_revision = saved_memory.revision();
    assert(!service_millennium_dos_research_debit_animation_request(game, bank, driver, video_driver,
        saved_memory, *retrace.vga, restore, bs, ds, vs, admitted, {}, {0x8000, 0},
        generation, fingerprint).accepted);
}
