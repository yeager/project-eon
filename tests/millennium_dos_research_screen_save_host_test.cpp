#include "engine/millennium_dos_research_screen_save_host.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto asset = [&](const char* hash) {
        return extract_verified_asset_by_sha256(argv[1],
            "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123", hash);
    };
    const auto game = asset("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto video = asset("ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
    const auto title = asset("3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6");
    assert(game && video && title);
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
    driver.load_segment = driver.vector_segment = 0x2300;
    driver.admitted_byte_count = video->size();
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
    driver.video_mode_request.mode = 0x0e;
    driver.video_mode_request.width = 640; driver.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(*video, driver.provenance,
        driver.driver_kind, 1, 0x2300);
    MillenniumDosVirtualVgaEonCompatibilityService vga(1,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(vga.execute_function_zero(*video, *title, driver, pending.checkpoint()).accepted);
    assert(vga.execute_ega_unaligned_bit_mask_write(*video, 1, 0x0adc, 0xff).accepted);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-screen-save-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    constexpr std::uint16_t cs = 0x4000;
    const auto byte = [&](unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0xb055U, 0x16U}, {0x4d2cU, 10U},
        {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i) byte(start + i, (*game)[start - 0x100U + i]);
    byte(0x0107, 0); byte(0x0108, 0xa0); byte(0x010a, 0); byte(0x010b, 0);
    byte(0x010c, 0); byte(0x010d, 0x60);
    byte(0xda05, 4); byte(0xda13, 5); byte(0x07d8, 0);
    for (unsigned p = 0; p < 4; ++p) for (unsigned i = 0; i < 0x2f80; ++i)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x0b40U + i},
            static_cast<std::uint8_t>(p + i));
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0xb060; prior.next_target = 0x4d2c; prior.ax = 5;
    const auto revision = memory.revision();
    assert(!save_millennium_dos_research_screen_live(*game, {}, prior, memory, vga).accepted);
    assert(memory.revision() == revision);
    const auto result = save_millennium_dos_research_screen_live(*game, *video, prior, memory, vga);
    assert(result.accepted && result.checkpoint.next_instruction == 0x4d33 && result.sha256.size() == 64);
    assert(result.saved.generation == 1 && result.saved.segment == 0x6000 && result.saved.offset == 0);
    assert(vga.checkpoint().last_ega_graphics_controller_value == 3);
    for (unsigned p = 0; p < 4; ++p)
        assert(memory.read_dos_owned_byte(0x6000, static_cast<std::uint16_t>(p * 0x2f80U + 0x123U))
            == static_cast<std::uint8_t>(p + 0x123U));
}
