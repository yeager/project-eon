#include "platform/deuteros_atari_wait_overlay.hpp"
#include "data/zip_archive.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 4 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    if (!disk) return 77;
    const auto tokens = eon::admit_all_game_text_from_source(eon::Game::deuteros, eon::Platform::atari_st,
        "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", *disk);
    const auto wait = std::find_if(tokens.begin(), tokens.end(), [](const auto& token) {
        return token.id == "deuteros.atari.prompt.please-wait";
    });
    assert(wait != tokens.end());
    assert(SDL_Init(0));
    auto* surface = SDL_CreateSurface(320, 200, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    std::array<std::uint16_t, 16> palette{};
    palette[1] = 0x777;
    eon::SdlLocalizedTextOverlay overlay;
    const SDL_FRect bounds{0, 0, 320, 200};
    const auto font_dir = std::filesystem::path(argv[3]);
    assert(!eon::make_deuteros_wait_overlay(*wait, "en", {}, palette));
    for (const auto language : eon::supported_launcher_languages()) {
        if (language == "en" || language == "en_GB") continue;
        const auto translator = eon::Translator::from_po_file(std::filesystem::path(argv[2]) / (std::string(language) + ".po"));
        const auto label = eon::make_deuteros_wait_overlay(*wait, language, translator, palette);
        assert(label && !label->mask_only && label->text == translator.translate("please wait"));
        assert(SDL_SetRenderDrawColor(renderer, 17, 34, 51, 255));
        assert(SDL_RenderClear(renderer));
        assert(overlay.draw(renderer, bounds, 320, 200, font_dir, std::span(&*label, 1)));
        assert(SDL_RenderPresent(renderer));
        bool changed = false, glyph = false;
        const auto* pixels = static_cast<const std::uint8_t*>(surface->pixels);
        for (int y = 0; y < 200; ++y) for (int x = 0; x < 320; ++x) {
            const auto* p = pixels + y * surface->pitch + x * 4;
            const bool same = p[0] == 17 && p[1] == 34 && p[2] == 51 && p[3] == 255;
            if (x < 120 || x >= 208 || y < 192) assert(same);
            else {
                changed |= !same;
                glyph |= p[0] != 0 || p[1] != 0 || p[2] != 0;
            }
        }
        assert(changed && glyph);
    }
    const auto missing = eon::make_deuteros_wait_overlay(*wait, "sv", {}, palette);
    assert(missing && missing->mask_only);
    assert(SDL_SetRenderDrawColor(renderer, 17, 34, 51, 255));
    assert(SDL_RenderClear(renderer));
    assert(overlay.draw(renderer, bounds, 320, 200, font_dir, std::span(&*missing, 1)));
    assert(SDL_RenderPresent(renderer));
    const auto* pixels = static_cast<const std::uint8_t*>(surface->pixels);
    for (int y = 192; y < 200; ++y) for (int x = 120; x < 208; ++x) {
        const auto* p = pixels + y * surface->pitch + x * 4;
        assert(p[0] == 0 && p[1] == 0 && p[2] == 0 && p[3] == 255);
    }
    overlay.clear();
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}
