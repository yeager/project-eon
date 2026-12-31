#include "display_geometry.hpp"
#include "display_pixel_coordinate.hpp"
#include "sdl_texture_reset.hpp"
#include "diagnostic_text_pages.hpp"
#include "platform/millennium_sdl_scancode.hpp"
#include "platform/deuteros_atari_pointer.hpp"
#include <SDL3/SDL.h>
#include <cassert>
#include <optional>
#include <string>
#include <vector>

int main() {
    const auto atari_first = eon::deuteros_atari_pointer_position({160, 0});
    const auto atari_middle = eon::deuteros_atari_pointer_position({640, 360});
    const auto atari_last = eon::deuteros_atari_pointer_position({1119.9F, 719.9F});
    assert(atari_first && atari_first->x == 0 && atari_first->y == 0);
    assert(atari_middle && atari_middle->x == 320 && atari_middle->y == 100);
    assert(atari_last && atari_last->x == 638 && atari_last->y == 199);
    assert(!eon::deuteros_atari_pointer_position({159, 360}));
    assert(!eon::deuteros_atari_pointer_position({1120, 360}));
    assert(!eon::deuteros_atari_pointer_position({640, 720}));
    const auto language = [](std::string_view id, std::uint16_t x, std::uint16_t y) {
        return eon::deuteros_atari_language_make_at(id, {x, y}, 88, 60, 64, 8);
    };
    assert(language("deuteros.atari.start.language.english", 128, 60) == 2);
    assert(language("deuteros.atari.start.language.french", 176, 67) == 3);
    assert(language("deuteros.atari.start.language.german", 302, 67) == 4);
    assert(!language("deuteros.atari.start.language.english", 126, 60));
    assert(!language("deuteros.atari.start.language.english", 304, 60));
    assert(!language("deuteros.atari.start.language.english", 176, 68));
    assert(!language("unknown", 176, 60));
    assert(eon::deuteros_atari_disk_prompt_hit({330, 250}));
    assert(!eon::deuteros_atari_disk_prompt_hit({950, 250}));
    eon::DeuterosAtariPointerInput atari_input;
    std::vector<eon::MillenniumInputLatch::Edge> edges;
    const auto deliver = [&](eon::MillenniumInputLatch::Edge edge) {
        edges.push_back(edge);
        return true;
    };
    atari_input.begin_frame(deliver);
    assert(atari_input.touch_button(true, atari_middle, deliver));
    assert(atari_input.mouse_button(true, true, atari_middle, deliver));
    assert(atari_input.touch_button(false, {}, deliver));
    assert(atari_input.mouse_button(true, false, {}, deliver));
    assert(edges.size() == 1 && edges[0].down && edges[0].positioned && edges[0].x == 320);
    atari_input.begin_frame(deliver);
    assert(edges.size() == 2 && !edges[1].down && !edges[1].positioned);
    assert(atari_input.mouse_button(false, true, atari_first, deliver));
    assert(edges.size() == 3 && edges[2].code == 1 && edges[2].down);
    assert(atari_input.mouse_button(false, false, {}, deliver));
    atari_input.reset();
    atari_input.begin_frame(deliver);
    assert(edges.size() == 3);
    // Physical keys retain their DOS make codes independently of keyboard layout.
    for (int i = 0; i < 10; ++i) {
        const auto key = static_cast<SDL_Scancode>(SDL_SCANCODE_F1 + i);
        assert(eon::millennium_set1_scancode(key) == 0x3b + i);
        assert(!eon::millennium_navigation_scancode(key));
    }
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_F11) == 0x57);
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_F12) == 0x58);
    assert(eon::millennium_set1_scancode(SDL_SCANCODE_KP_5) == 0x4c);
    for (const auto& [key, scan] : {std::pair{SDL_SCANCODE_KP_7, 0x47},
             {SDL_SCANCODE_KP_8, 0x48}, {SDL_SCANCODE_KP_9, 0x49},
             {SDL_SCANCODE_KP_4, 0x4b}, {SDL_SCANCODE_KP_6, 0x4d},
             {SDL_SCANCODE_KP_1, 0x4f}, {SDL_SCANCODE_KP_2, 0x50},
             {SDL_SCANCODE_KP_3, 0x51}, {SDL_SCANCODE_KP_0, 0x52},
             {SDL_SCANCODE_KP_PERIOD, 0x53}})
        assert(eon::millennium_set1_scancode(key) == scan);
    assert(!eon::millennium_navigation_scancode(SDL_SCANCODE_KP_5));
    for (const auto& [key, scan] : {std::pair{SDL_SCANCODE_KP_8, 0x48},
             {SDL_SCANCODE_KP_2, 0x50}, {SDL_SCANCODE_KP_4, 0x4b}, {SDL_SCANCODE_KP_6, 0x4d}}) {
        const auto slot = eon::millennium_keypad_latch_code(key);
        assert(slot && !eon::millennium_navigation_code(*slot));
        assert(eon::millennium_latch_set1(*slot) == scan);
        assert(eon::millennium_shared_latch_peer(*slot) == scan);
        assert(eon::millennium_shared_latch_peer(static_cast<std::uint8_t>(scan)) == *slot);
    }
    assert(!eon::millennium_keypad_latch_code(SDL_SCANCODE_UP));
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
