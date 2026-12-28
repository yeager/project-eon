#include "platform/millennium_atari_disk_prompt_overlay.hpp"
#include "data/fat12.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 4 || !std::filesystem::exists(argv[1])) return 77;
    const auto image = eon::extract_verified_asset_by_sha256(argv[1],
        "0056e9fe1bae35ba61660a4b563772e4037e8a6390d1f579ec160044e80a1d69",
        "3f090651ee586cf32a3f37f41b748ba36c78799e7bf761b66ddca2352579afe7");
    if (!image) return 77;
    const eon::Fat12Disk disk{std::span<const std::uint8_t>(*image)};
    const auto* entry = disk.find("MILL22B.INF");
    assert(entry);
    auto module = disk.read(*entry);
    const auto tokens = eon::admit_all_game_text_from_source(
        eon::Game::millennium, eon::Platform::atari_st, "MILL22B.INF", module);
    assert(tokens.size() == 2 && tokens[0].source_offset == 0xc0d6 && tokens[1].source_offset == 0xc0eb);
    module[0xc0d6] ^= 1U;
    bool rejected = false;
    try {
        static_cast<void>(eon::admit_all_game_text_from_source(
            eon::Game::millennium, eon::Platform::atari_st, "MILL22B.INF", module));
    } catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);

    // A patterned screen preimage tests the presentation projection only.
    // The text tokens above are admitted from the unmodified original module.
    eon::MillenniumAtariPostConfigEntryCheckpoint checkpoint;
    checkpoint.state = eon::MillenniumAtariPostConfigEntryState::local_call_trap_boundary;
    checkpoint.local_call_trap_selector = 7;
    checkpoint.bytecode_text_screen_pointers = {0xf9e01, 0xfa301};
    checkpoint.bytecode_text_foreground_index = 1;
    checkpoint.local_call_copy_source_address = 0xf9680;
    checkpoint.local_call_copy_source_bytes.resize(0x5f00, 0);
    checkpoint.local_call_copy_source_bytes[0xf9e01 - 0xf9680] = 0x80;
    std::array<std::uint16_t, 16> palette{};
    palette[1] = 0x777;
    assert(eon::make_millennium_atari_disk_prompt_overlay(checkpoint, tokens, "en", {}, palette).empty());
    assert(SDL_Init(0));
    auto* surface = SDL_CreateSurface(320, 200, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    eon::SdlLocalizedTextOverlay overlay;
    const SDL_FRect bounds{0, 0, 320, 200};
    for (const auto language : eon::supported_launcher_languages()) {
        if (language == "en" || language == "en_GB") continue;
        const auto translator = eon::Translator::from_po_file(
            std::filesystem::path(argv[2]) / (std::string(language) + ".po"));
        const auto labels = eon::make_millennium_atari_disk_prompt_overlay(
            checkpoint, tokens, language, translator, palette);
        assert(labels.size() == 2 && !labels[0].mask_only && !labels[1].mask_only);
        assert(labels[0].x == 8 && labels[0].y == 48 && labels[0].width == 144);
        assert(labels[1].x == 8 && labels[1].y == 56 && labels[1].width == 120);
        assert(labels[0].background_indices[0] == 1);
        assert(SDL_SetRenderDrawColor(renderer, 17, 34, 51, 255));
        assert(SDL_RenderClear(renderer));
        assert(overlay.draw(renderer, bounds, 320, 200, argv[3], labels));
        assert(SDL_RenderPresent(renderer));
        const auto* pixels = static_cast<const std::uint8_t*>(surface->pixels);
        assert(pixels[0] == 17 && pixels[1] == 34 && pixels[2] == 51);
    }
    const auto missing = eon::make_millennium_atari_disk_prompt_overlay(checkpoint, tokens, "sv", {}, palette);
    assert(missing.size() == 2 && missing[0].mask_only && missing[1].mask_only);
    checkpoint.state = eon::MillenniumAtariPostConfigEntryState::crawcin_flag_branch_observed;
    assert(eon::make_millennium_atari_disk_prompt_overlay(checkpoint, tokens, "sv", {}, palette).empty());
    overlay.clear();
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}
