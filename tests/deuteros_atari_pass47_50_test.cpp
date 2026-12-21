#include "engine/deuteros_atari_state0_pass47_50.hpp"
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
    std::array<std::uint8_t, 0x466> sprites{};
    std::array<std::uint8_t, 32000> a{}, b{};
    std::array<std::uint8_t, 0x3020> scratch{};
    std::copy_n(game->begin() + (0x16ee4 - 0x13200), sprites.size(), sprites.begin());
    assert(eon::advance_deuteros_atari_state0_initial_sprites(*game, dispatch, std::span(sprites).first(0x358)));
    const auto first = eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *installed, vbl, palette, 0, 0xb000, 0x71100, 0xb000, slots, a);
    assert(first);
    std::array<std::uint8_t, 32000> previous{}, next{};
    eon::DeuterosAtariSpriteCache cache;
    for (unsigned pass = 2; pass <= 46; ++pass) {
        const auto effects = eon::advance_deuteros_atari_state0_scripts(*payload, slots);
        assert(effects);
        for (std::size_t n = 0; n < effects->count; ++n) {
            const auto& effect = effects->entries[n];
            if (effect.kind == eon::AtariState0ScriptEffectKind::sprite_descriptors)
                assert(eon::project_deuteros_atari_state0_descriptors(*payload, effect.first, sprites));
        }
        assert(eon::render_deuteros_atari_state0(*payload, slots, scratch, cache, previous));
    }
    eon::DeuterosAtariState0VirtualVideo video;
    video.generation = 9; video.setscreen_applied = true;
    video.logical_screen = video.physical_screen = 0x71100;
    for (unsigned pass = 47; pass <= 50; ++pass) {
        if (pass == 50) {
            const auto saved_slots = slots;
            const auto saved_sprites = sprites;
            assert(!eon::advance_deuteros_atari_state0_pass47_50(
                *payload, video, pass, false, slots, sprites, previous, next, scratch, cache));
            assert(slots == saved_slots && sprites == saved_sprites);
        }
        const auto tick = eon::advance_deuteros_atari_state0_pass47_50(
            *payload, video, pass, true, slots, sprites, previous, next, scratch, cache);
        assert(tick && tick->frame_counter == pass);
        const auto sync = eon::advance_deuteros_atari_state0_pass47_50_setscreen(*tick, true, video);
        assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
        previous = next;
    }
    assert(slots[0] == 0 && slots[1] == 7 && slots[2] == 0 && slots[3] == 8);
    assert(slots[4] == 0 && slots[5] == 105 && slots[8] == 0 && slots[9] == 0);
    assert(sprites[0] == payload->payload_read[0xdd0] && sprites[1] == payload->payload_read[0xdd1]);
    assert(eon::to_hex(eon::sha256(sprites)) == "6dde6de3b26d85d78ce39769efcb1e758a9469f9fb3fd7ab6143ffc9ec0f1ee3");
    assert(eon::to_hex(eon::sha256(previous)) == "bdcf6106f0cebaa5ea7acb1349d463bc1f8c6fcebc0617f21b30ebec9212c408");
}
