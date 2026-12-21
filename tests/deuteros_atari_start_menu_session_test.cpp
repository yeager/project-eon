#include "platform/deuteros_atari_start_menu_sdl.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    using Session = eon::AtariStartMenuSession;
    const eon::AtariStartMenuVideoEntry entry{7, 0x16e4e, 0x71100, 0, 0};
    assert(!Session::begin(*disk, {0, 0x16e4e, 0x71100, 0, 0}, 0));
    assert(!Session::begin(*disk, {7, 0x16e4e, 0, 0, 0}, 0));
    assert(!Session::begin(*disk, {7, 0x16e4e, 0x71100, 1, 0}, 0));
    assert(!Session::begin(*disk, entry, 5));
    auto session = Session::begin(*disk, entry, 0);
    assert(session);
    assert(eon::to_hex(eon::sha256(session->overlay(false).screen)) ==
        "bcead0d65a8ca4ccfe949e20d88226e77d48beb05d8d3981653ee2183225af8d");
    const auto& palette = session->palette();
    assert(palette[0] == 0 && palette[1] == 0x553 && palette[15] == 0x777);
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_2;
    assert(eon::handle_atari_start_menu_sdl_event(*session, event));
    assert(!session->selection()); // The source is still waiting for its first zero.
    event.key.repeat = true;
    assert(eon::handle_atari_start_menu_sdl_event(*session, event));
    assert(!session->selection());
    event.type = SDL_EVENT_KEY_UP;
    event.key.repeat = false;
    assert(eon::handle_atari_start_menu_sdl_event(*session, event));
    event.type = SDL_EVENT_KEY_DOWN;
    assert(eon::handle_atari_start_menu_sdl_event(*session, event));
    assert(session->selection() == 2);
    assert(session->choice().project_image());
    auto other = Session::begin(*disk, entry, 3);
    assert(other);
    other->poll();
    assert(!other->selection());
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    assert(eon::handle_atari_start_menu_sdl_event(*other, event));
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_3;
    assert(eon::handle_atari_start_menu_sdl_event(*other, event));
    assert(other->selection() == 3);
}
