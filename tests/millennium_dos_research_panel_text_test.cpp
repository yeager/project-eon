#include "engine/millennium_dos_research_panel_text.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>

void test_millennium_dos_research_panel_text(std::span<const std::uint8_t> game,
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
    video.video_mode_request.mode = 0x0e;
    video.video_mode_request.width = 640; video.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(video_driver, video.provenance,
        video.driver_kind, generation, 0x2300);
    MillenniumDosVirtualVgaEonCompatibilityService vga(generation,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(vga.execute_function_zero(video_driver, title, video, pending.checkpoint()).accepted);
    assert(vga.execute_ega_unaligned_bit_mask_write(video_driver, generation, 0x0adc, 0xff).accepted);
    assert(vga.execute_ega_panel_rectangle(video_driver, generation).accepted);

    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-panel-text-media", true, {}};
    const auto put = [&](NativeRuntimeLocation location, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, location, MemoryTransferElementWidth::byte,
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
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i}, 0);
    assert(memory.apply(setup).accepted);
    setup = {"test-research-panel-text-driver-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs); byte(cs, 0xda05, 4);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x668); word(ds, 0x68a, 0x798);
    assert(memory.apply(setup).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    const auto revision = memory.revision();
    const auto run = [&](std::uint16_t index, std::span<const AdmittedGameText> text) {
        return execute_millennium_dos_research_panel_text(game, bank, driver, memory, vga,
            cs, bs, ds, index, generation, text);
    };
    assert(!run(0x100, {}).accepted);
    assert(!run(0x122, admitted).accepted);
    // The file-panel heading $12e is 165 source bytes long, including
    // controls. It must traverse the former 128-byte boundary.
    for (const auto& [index, count] : {std::pair{0x100U, 1U}, {0x121U, 2U}, {0x123U, 2U}, {0xd6U, 3U}, {0x12eU, 5U}}) {
        const auto result = run(static_cast<std::uint16_t>(index), admitted);
        assert(result.accepted && result.memory && result.vga && result.placements.size() == count);
        assert(result.memory->display_revision() > memory.display_revision());
        const auto view = millennium_dos_research_presentation(generation, result.placements);
        assert(view && view->selected_text.size() == count);
        assert(memory.revision() == revision);
    }
}
