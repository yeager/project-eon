#include "engine/millennium_dos_industry_panel_text.hpp"
#include "engine/millennium_dos_industry_panel_number.hpp"
#include "engine/millennium_dos_industry_panel_input.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

void test_millennium_dos_industry_panel_host(std::span<const std::uint8_t> game,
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
    NativeRuntimeEffectBatch setup{"test-industry-host-source", true, {}};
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
    setup = {"test-industry-host-state", true, {}};
    word(0, 0x024c, 0); word(0, 0x024e, ds); word(cs, 0x0116, bs); byte(cs, 0xda05, 4);
    word(cs, 0xa19e, 0);
    word(ds, 0x20, 0); word(ds, 0x22, 0); word(ds, 0x688, 0x678); word(ds, 0x68a, 0x608);
    byte(cs, 0xda17, 0); word(cs, 0xda18, 1234); byte(cs, 0x06db, 0);
    word(cs, 0xda27, 4321); byte(cs, 0xda26, 7); word(cs, 0xda35, 321);
    word(cs, 0xda37, 0x0307);
    byte(cs, 0x07f9, 0); byte(cs, 0x07d9, 1); byte(cs, 0x07d8, 0);
    assert(memory.apply(setup).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation = generation; seq.game_segment = cs; seq.cx = 0x7521;
    seq.map_navigation = true; seq.next_instruction = 0x753a; seq.next_target = 0x0666; seq.ax = 0x12a;
    std::string error;
    auto missing_memory = memory; auto missing_vga = vga;
    assert(!render_millennium_dos_industry_panel_text(game, bank, driver, missing_memory,
        missing_vga, ds, seq, {}, error));
    const auto heading = render_millennium_dos_industry_panel_text(game, bank, driver,
        memory, vga, ds, seq, admitted, error);
    if (!heading) throw std::runtime_error(error);
    assert(heading && heading->size() == 1);
    auto next = advance_millennium_dos_industry_panel_prefix(game, memory, seq);
    assert(next.accepted); seq = next.checkpoint;
    const auto layout = render_millennium_dos_industry_panel_text(game, bank, driver,
        memory, vga, ds, seq, admitted, error);
    assert(layout && layout->size() == 3);
    next = advance_millennium_dos_industry_panel_prefix(game, memory, seq);
    assert(next.accepted); seq = next.checkpoint;
    for (unsigned n = 0; n < 32 && seq.next_instruction != 0x7593; ++n) {
        if (seq.next_target == 0x05ce) {
            const auto part = render_millennium_dos_industry_panel_text(game, bank, driver,
                memory, vga, ds, seq, admitted, error);
            if (!part) throw std::runtime_error(std::to_string(seq.next_instruction) + "/"
                + std::to_string(seq.next_target) + "/" + std::to_string(seq.cx) + ": " + error);
            assert(part && part->size() == 1);
        } else {
            assert(draw_millennium_dos_industry_panel_number(game, driver, memory, vga, ds, seq, error));
        }
        const auto bx = seq.next_instruction == 0x7550
            ? std::optional<std::uint16_t>{seq.industry_panel_saved_bx} : std::nullopt;
        next = advance_millennium_dos_industry_panel_detail(game, memory, seq, bx);
        assert(next.accepted);
        if (!next.effects.effects.empty()) assert(memory.apply(next.effects).accepted);
        seq = next.checkpoint;
    }
    assert(seq.next_instruction == 0x7593);
    assert(!poll_millennium_dos_industry_input(game, memory, seq, std::nullopt).accepted);
    const auto released = poll_millennium_dos_industry_input(game, memory, seq, MillenniumDosMouseState{});
    assert(released.accepted && !released.down);
    auto pressed = MillenniumDosMouseState{}; pressed.buttons = 1;
    const auto input = poll_millennium_dos_industry_input(game, memory, seq, pressed);
    assert(input.accepted && input.down);
}

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto archive = eon::ZipArchive::open_verified(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123");
    const auto game = archive.extract_asset_by_sha256(
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = archive.extract_asset_by_sha256(
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    const auto driver = archive.extract_asset_by_sha256(
        "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    const auto video = archive.extract_asset_by_sha256(
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
    const auto title = archive.extract_asset_by_sha256(
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6");
    if (!game || !bank || !driver || !video || !title) return 1;
    test_millennium_dos_industry_panel_host(*game, *bank, *driver, *title, *video);
}
