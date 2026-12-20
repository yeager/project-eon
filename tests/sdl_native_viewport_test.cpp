#include "display_geometry.hpp"
#include "display_pixel_coordinate.hpp"
#include "sdl_texture_reset.hpp"
#include "diagnostic_text_pages.hpp"
#include "platform/millennium_sdl_scancode.hpp"
#include <SDL3/SDL.h>
#include <cassert>
#include <optional>
#include <string>

int main() {
    // Physical keys retain their DOS make codes independently of keyboard layout.
    for (int i = 0; i < 10; ++i) {
        const auto key = static_cast<SDL_Scancode>(SDL_SCANCODE_F1 + i);
        assert(eon::millennium_set1_scancode(key) == 0x3b + i);
        assert(!eon::millennium_navigation_scancode(key));
    }
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_F11) == 0x57);
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_F12) == 0x58);
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_KP_5) == 0x4c);
    assert(!eon::millennium_navigation_scancode(SDL_SCANCODE_KP_5));
    assert(eon::millennium_navigation_scancode(SDL_SCANCODE_UP) == 0x48);
    assert(eon::millennium_navigation_scancode(SDL_SCANCODE_DOWN) == 0x50);
    assert(eon::millennium_navigation_scancode(SDL_SCANCODE_LEFT) == 0x4b);
    assert(eon::millennium_navigation_scancode(SDL_SCANCODE_RIGHT) == 0x4d);
    assert(!eon::millennium_set1_scancode(SDL_SCANCODE_UP));
    assert(!eon::millennium_set1_scancode(SDL_SCANCODE_UNKNOWN));
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_A) == 0x1e);
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_Z) == 0x2c);
    const std::string diagnostic = [] {
        std::string value;
        for (int i = 0; i < 180; ++i) value += "日本語\n";
        return value;
    }();
    const auto pages = eon::diagnostic_text_pages(diagnostic);
    std::string reconstructed;
    for (const auto& page : pages) {
        assert(!page.empty());
        assert((static_cast<unsigned char>(page.front()) & 0xc0U) != 0x80U);
        reconstructed += page;
    }
    assert(pages.size() > 1 && reconstructed == diagnostic);
    assert(eon::diagnostic_text_pages("").size() == 1);
    auto* surface = SDL_CreateSurface(1280, 720, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    auto* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC, 2, 2);
    assert(texture);
    const unsigned char pixels[] = {255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255};
    assert(SDL_UpdateTexture(texture, nullptr, pixels, 8));
    const auto viewport = eon::deuteros_frame_viewport(true, 4.0F / 3.0F);
    const SDL_FRect rect{viewport.x, viewport.y, viewport.width, viewport.height};
    assert(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
    assert(SDL_RenderClear(renderer));
    assert(SDL_RenderTexture(renderer, texture, nullptr, &rect));
    assert(SDL_RenderPresent(renderer));
    Uint8 r, g, b, a;
    assert(SDL_ReadSurfacePixel(surface, 10, 360, &r, &g, &b, &a));
    assert(r == 0 && g == 0 && b == 0);
    assert(SDL_ReadSurfacePixel(surface, 200, 30, &r, &g, &b, &a));
    assert(r == 255 && g == 0 && b == 0);
    assert(!eon::display_to_game_point(viewport, {10, 360}, 320, 200));
    const auto point = eon::display_to_game_point(viewport, {640, 360}, 320, 200);
    assert(point && point->x == 160 && point->y == 100);
    // The last fractional pixel must never produce an out-of-range coordinate.
    assert(eon::display_pixel_coordinate(319.9F, 320) == 319);
    assert(eon::display_pixel_coordinate(199.9F, 200) == 199);
    assert(eon::display_pixel_coordinate(159.9F, 320) == 159);
    assert(eon::display_pixel_coordinate(-1.0F, 320) == 0);
    // A device reset must revoke the upload identity even when the game
    // revision is unchanged. The next frame can then recreate and upload.
    std::optional<unsigned> generation = 7, revision = 42;
    eon::reset_sdl_texture(texture, generation, revision);
    assert(!texture && !generation && !revision);
    eon::reset_sdl_texture(texture, generation, revision);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC, 2, 2);
    assert(texture && SDL_UpdateTexture(texture, nullptr, pixels, 8));
    generation = 7;
    revision = 42;
    assert(SDL_RenderClear(renderer));
    assert(SDL_RenderTexture(renderer, texture, nullptr, &rect));
    assert(SDL_RenderPresent(renderer));
    assert(SDL_ReadSurfacePixel(surface, 200, 30, &r, &g, &b, &a));
    assert(r == 255 && g == 0 && b == 0);
    eon::reset_sdl_texture(texture, generation, revision);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
}
