#include "engine/deuteros_atari_start_menu_overlay.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    std::vector<std::uint8_t> screen(32000);
    auto original = eon::project_atari_start_menu_overlay(*disk, screen, false);
    assert(original && eon::to_hex(eon::sha256(original->screen)) ==
        "bcead0d65a8ca4ccfe949e20d88226e77d48beb05d8d3981653ee2183225af8d");
    assert(original->labels[0].x == 136 && original->labels[0].y == 80
        && original->labels[0].width == 56);
    assert(original->labels[1].y == 88 && original->labels[1].width == 64);
    assert(original->labels[2].y == 96 && original->labels[2].width == 56);
    std::fill(screen.begin(), screen.end(), 0x5a);
    const auto unmasked = eon::project_atari_start_menu_overlay(*disk, screen, false);
    auto localized = eon::project_atari_start_menu_overlay(*disk, screen, true);
    assert(localized && unmasked);
    for (unsigned y = 0; y < 200; ++y) {
        for (unsigned xbyte = 0; xbyte < 40; ++xbyte) {
            const auto offset = y * 160 + (xbyte / 2) * 8 + xbyte % 2;
            const bool cleared = y >= 80 && y < 104
                && xbyte >= 17 && xbyte < (y >= 88 && y < 96 ? 25U : 24U);
            for (unsigned plane = 0; plane < 4; ++plane)
                assert(localized->screen[offset + plane * 2] ==
                    (cleared ? 0 : unmasked->screen[offset + plane * 2]));
        }
    }
    assert(!eon::project_atari_start_menu_overlay(*disk, {}, false));
    auto keyboard = eon::AtariStartMenuKeyboard::begin(*disk);
    assert(keyboard);
    assert(keyboard->poll(0) == 0);
    assert(keyboard->poll(2) == '1' && keyboard->poll(2) == 0);
    assert(keyboard->poll(0) == 0 && keyboard->poll(3) == '2');
    assert(!keyboard->poll(99) && keyboard->poll(3) == 0);
    assert(keyboard->poll(0) == 0 && keyboard->poll(4) == '3');
}
