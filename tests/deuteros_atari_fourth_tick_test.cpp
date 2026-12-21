#include "engine/deuteros_atari_state0_fourth_tick.hpp"
#include "engine/deuteros_atari_state0_initial_sprites.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto game = eon::read_deuteros_atari_physical_raw_range(*disk, 0x4800, 0x4800);
    assert(game);
    const eon::DeuterosAtariState0InitialDispatch dispatch{9, 0, 0x16800, true, 0x138ea};
    const auto payload = eon::read_deuteros_atari_state0_initial_payload(*game, *disk, dispatch);
    assert(payload);
    eon::DeuterosAtariVirtualPaletteMemory palette;
    palette.generation = 9;
    const auto trap = eon::advance_deuteros_atari_state0_palette_header(*payload, palette);
    assert(trap && eon::complete_deuteros_atari_state0_palette_xbios6(*payload, *trap, true, palette));
    eon::DeuterosAtariVirtualVbl vbl;
    vbl.generation = 9; vbl.queue_address = 0x9000;
    const auto installed = eon::advance_deuteros_atari_state0_vbl(*game, *payload, *trap, true, 42, palette, vbl);
    assert(installed);
    std::array<std::uint8_t, 4 * 0x18> slots{};
    std::array<std::uint8_t, 0x3e6> sprites{};
    std::array<std::uint8_t, 32000> screen{}, previous{};
    std::array<std::uint8_t, 0x3020> scratch{};
    std::copy_n(game->begin() + (0x16ee4 - 0x13200), sprites.size(), sprites.begin());
    assert(eon::advance_deuteros_atari_state0_initial_sprites(*game, dispatch, std::span(sprites).first(0x358)));
    const auto first = eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *installed, vbl, palette, 0, 0xb000, 0x71100, 0xb000, slots, screen);
    assert(first);
    eon::DeuterosAtariState0VirtualVideo video;
    video.generation = 9;
    const auto first_sync = eon::advance_deuteros_atari_state0_setscreen(*game, *first, screen, true, video);
    assert(first_sync && eon::complete_deuteros_atari_state0_vsync(*first_sync, true, video));
    const auto second = eon::advance_deuteros_atari_state0_second_tick(
        *game, *payload, video, palette, true, 1, 0xb000, 0x71100, 0x71100, slots, sprites, screen);
    assert(second);
    const auto second_sync = eon::advance_deuteros_atari_state0_tick_setscreen(*second, true, video);
    assert(second_sync && eon::complete_deuteros_atari_state0_vsync(*second_sync, true, video));
    const auto third = eon::advance_deuteros_atari_state0_third_tick(
        *game, *payload, video, 2, 0xb000, 0x71100, 0xb000, slots, screen);
    assert(third);
    const auto third_sync = eon::advance_deuteros_atari_state0_tick_setscreen(*third, true, video);
    assert(third_sync && eon::complete_deuteros_atari_state0_vsync(*third_sync, true, video));
    previous = screen;
    eon::DeuterosAtariSpriteCache cache;
    auto corrupt = previous;
    corrupt[0] ^= 1;
    const auto original_slots = slots;
    assert(!eon::advance_deuteros_atari_state0_fourth_tick(
        *game, *payload, video, 0xb000, 0x71100, 0x71100, slots, corrupt, screen, scratch, cache));
    assert(slots == original_slots && cache.key == 0xffff);
    const auto fourth = eon::advance_deuteros_atari_state0_fourth_tick(
        *game, *payload, video, 0xb000, 0x71100, 0x71100, slots, previous, screen, scratch, cache);
    assert(fourth && fourth->frame_counter == 4 && cache.key == 0x8000
        && cache.width == 28 && cache.height == 0x804d);
    assert(slots[5] == 181 && slots[7] == 6 && slots[9] == 0x26
        && slots[0x18] == 0x80 && slots[0x19] == 0);
    assert(eon::to_hex(eon::sha256(screen)) ==
        "e0f789c21473a6fa41c84c2afc8c214dd4531e26326ddaea97a6f37c36d4cb63");
    const auto sync = eon::advance_deuteros_atari_state0_fourth_setscreen(*fourth, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
}
