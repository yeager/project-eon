#include "data/zip_archive.hpp"
#include "engine/millennium_dos_file_access_error_text_render.hpp"
#include "engine/millennium_dos_file_access_error_display.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2) return 77;
    const auto path = std::filesystem::path(argv[1]) / "Millennium-Return-to-Earth_DOS_EN.zip";
    if (!std::filesystem::exists(path)) return 77;
    const auto archive = ZipArchive::open_verified(path,
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123");
    const auto asset = [&](std::string_view hash) {
        const auto result = archive.extract_asset_by_sha256(hash);
        assert(result);
        return *result;
    };
    const auto game = asset("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = asset("1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    const auto driver = asset("063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    const auto title = asset("3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6");
    const auto video_driver = asset("ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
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
    NativeRuntimeEffectBatch setup{"file-error-text-fixture", true, {}};
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value));
        byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < game.size(); ++i) byte(cs, 0x100U + i, game[i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(bs, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(ds, i, driver[i]);
    for (unsigned i = 0; i < video_driver.size(); ++i) byte(0x2300, i, video_driver[i]);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    const auto initialized = memory.apply(setup);
    if (!initialized.accepted) throw std::runtime_error(initialized.error);
    setup = {"file-error-text-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs);
    word(0, 0x0244, 0); word(0, 0x0246, 0x2300);
    byte(cs, 0xda05, 4); byte(cs, 0x07d8, 0); byte(cs, 0x011f, 7);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x668); word(ds, 0x68a, 0x798);
    assert(memory.apply(setup).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    const MillenniumDosFilePanelStep call{0xc66c, 0x0666};
    for (const auto& returned : {MillenniumDosFileAccessContinuation{0xc652, 3, true},
             {0xc657, 3, true}, {0xc657, 2, true}}) {
        assert(memory.apply({"file-error-code-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda00}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, returned.handle_or_error}}}).accepted);
        const auto revision = memory.revision();
        auto frame = memory;
        const auto rectangle = draw_millennium_dos_file_access_error_rectangle(
            game, frame, vga.checkpoint(), video_driver, 0x2300, cs, returned);
        assert(rectangle.accepted && frame.apply(rectangle.effects).accepted);
        const auto service = finish_millennium_dos_file_access_error_rectangle(
            frame, game, cs, returned, rectangle);
        assert(service && service->instruction == call.instruction && service->target == call.target);
        const auto run = [&](std::span<const AdmittedGameText> text, MillenniumDosFilePanelStep step) {
            return execute_millennium_dos_file_access_error_text(game, bank, driver, frame, vga,
                cs, bs, ds, returned, step, generation, text);
        };
        assert(!run({}, call).accepted);
        assert(!run(admitted, {0xc66c, 0x0596}).accepted);
        const auto result = run(admitted, call);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.memory && result.vga && result.placements.size() == 1);
        assert(result.memory->display_revision() > frame.display_revision());
        assert(memory.revision() == revision);
    }
}
