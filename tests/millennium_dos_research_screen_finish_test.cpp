#include "engine/millennium_dos_research_screen_finish.hpp"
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
    const auto text = asset("063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    assert(game && video && title && text);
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
    NativeRuntimeEffectBatch setup{"research-screen-finish-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    constexpr std::uint16_t cs = 0x4000, ts = 0x7000, vs = 0x8000;
    for (unsigned i = 0; i < game->size(); ++i) byte(cs, 0x100U + i, (*game)[i]);
    for (unsigned i = 0; i < text->size(); ++i) byte(ts, i, (*text)[i]);
    for (unsigned i = 0; i < video->size(); ++i) byte(vs, i, (*video)[i]);
    for (unsigned p = 0; p < 4; ++p) for (unsigned i = 0; i < 16000; ++i)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), i}, 0);
    assert(memory.apply(setup).accepted);
    setup = {"research-screen-finish-state", true, {}};
    byte(0, 0x024c, 0); byte(0, 0x024d, 0); byte(0, 0x024e, 0); byte(0, 0x024f, 0x70);
    byte(0, 0x0244, 0); byte(0, 0x0245, 0); byte(0, 0x0246, 0); byte(0, 0x0247, 0x80);
    byte(cs, 0x0107, 0); byte(cs, 0x0108, 0xa0); byte(cs, 0x010a, 0); byte(cs, 0x010b, 0);
    byte(cs, 0x010c, 0); byte(cs, 0x010d, 0x60);
    byte(cs, 0xda05, 4); byte(cs, 0xda13, 5); byte(cs, 0x07d8, 0); byte(cs, 0x07d9, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0xb060; prior.next_target = 0x4d2c; prior.ax = 5;
    const auto saved = save_millennium_dos_research_screen_live(*game, *video, prior, memory, vga);
    assert(saved.accepted);
    auto invalid = saved; invalid.sha256[0] = invalid.sha256[0] == '0' ? '1' : '0';
    const auto revision = memory.revision();
    assert(!finish_millennium_dos_research_object_screen(*game, *text, ts, *video, vs, invalid, memory, vga).accepted);
    assert(memory.revision() == revision);
    const auto result = finish_millennium_dos_research_object_screen(*game, *text, ts, *video, vs, saved, memory, vga);
    assert(result.accepted && result.checkpoint.next_instruction == 0xb060
        && result.checkpoint.next_target == 0x9dd5);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 48U * 80U + 7U}) == 255);
}
