#include "engine/millennium_dos_research_resource_check.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>

void test_millennium_dos_research_resource_check(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver) {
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
    NativeRuntimeEffectBatch setup{"test-research-resource-check", true, {}};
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
    for (unsigned p = 0; p < 4; ++p) for (unsigned i = 0; i < 16000; ++i)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), i}, 0);
    assert(memory.apply(setup).accepted);
    setup = {"test-research-resource-check-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs); byte(cs, 0xda05, 4);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x668); word(ds, 0x68a, 0x798);
    word(cs, 0x12fa, 1); word(cs, 0xda20, 0x12cc); byte(cs, 0xda13, 0); byte(cs, 0x07d8, 0);
    word(cs, 0x1302, 1);
    word(cs, 0x7c66, 0x0c0a); byte(cs, 0x7c1e, 15); byte(cs, 0x06db, 0);
    byte(cs, 0x7c12, 0x16); byte(cs, 0x7c15, 0x10); byte(cs, 0x7c17, 0);
    byte(cs, 0x2824, 0xc0); byte(cs, 0x2825, 0);
    word(cs, 0x2826, 1); word(cs, 0x2828, 100); word(cs, 0x282a, 0);
    word(cs, 0x130a, 2); word(cs, 0x130c, 3);
    assert(memory.apply(setup).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    const auto revision = memory.revision();
    const auto run = [&](std::uint16_t source, std::uint16_t count, std::span<const AdmittedGameText> text) {
        return execute_millennium_dos_research_resource_check(game, bank, driver, memory, vga,
            cs, bs, ds, source, 0x0b17, count, generation, text);
    };
    assert(!run(0x2825, 6, admitted).accepted && !run(0x2824, 7, admitted).accepted);
    assert(!run(0x2824, 6, {}).accepted);
    const auto result = run(0x2824, 6, admitted);
    assert(result.accepted && result.memory && result.vga && result.placements.size() == 2);
    assert(result.memory->read_dos_owned_byte(cs, 0x7c65) == 1);
    assert(result.memory->read_dos_owned_byte(cs, 0x7c64) == 4);
    assert(result.memory->display_revision() > memory.display_revision() && memory.revision() == revision);
    const auto view = millennium_dos_research_presentation(generation, result.placements);
    assert(view && view->selected_text.size() == 2);
}
