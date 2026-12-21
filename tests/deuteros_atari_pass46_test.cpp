#include "engine/deuteros_atari_state0_pass45_46.hpp"
#include "engine/deuteros_atari_state0_script.hpp"
#include "engine/deuteros_atari_state0_renderer.hpp"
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
    std::array<std::uint8_t, 32000> a{}, b{};
    std::array<std::uint8_t, 0x3020> scratch{};
    std::copy_n(game->begin() + (0x16ee4 - 0x13200), sprites.size(), sprites.begin());
    assert(eon::advance_deuteros_atari_state0_initial_sprites(*game, dispatch, std::span(sprites).first(0x358)));
    const auto first = eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *installed, vbl, palette, 0, 0xb000, 0x71100, 0xb000, slots, a);
    assert(first);
    auto interpreted_slots = slots;
    std::array<std::uint8_t, 0x3020> rendered_scratch{};
    std::array<std::uint8_t, 32000> rendered_screen{};
    eon::DeuterosAtariSpriteCache rendered_cache;
    const auto compare_scripts = [&](const auto& reference) {
        const auto effects = eon::advance_deuteros_atari_state0_scripts(*payload, interpreted_slots);
        assert(effects && interpreted_slots == slots);
        assert(eon::render_deuteros_atari_state0(*payload, slots, rendered_scratch, rendered_cache, rendered_screen));
        assert(rendered_screen == reference);
    };
    eon::DeuterosAtariState0VirtualVideo video;
    video.generation = 9;
    auto sync = eon::advance_deuteros_atari_state0_setscreen(*game, *first, a, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    const auto second = eon::advance_deuteros_atari_state0_second_tick(
        *game, *payload, video, palette, true, 1, 0xb000, 0x71100, 0x71100, slots, sprites, b);
    assert(second);
    compare_scripts(b);
    sync = eon::advance_deuteros_atari_state0_tick_setscreen(*second, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    const auto third = eon::advance_deuteros_atari_state0_third_tick(
        *game, *payload, video, 2, 0xb000, 0x71100, 0xb000, slots, a);
    assert(third);
    compare_scripts(a);
    sync = eon::advance_deuteros_atari_state0_tick_setscreen(*third, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    eon::DeuterosAtariSpriteCache cache;
    const auto fourth = eon::advance_deuteros_atari_state0_fourth_tick(
        *game, *payload, video, 0xb000, 0x71100, 0x71100, slots, a, b, scratch, cache);
    assert(fourth);
    compare_scripts(b);
    sync = eon::advance_deuteros_atari_state0_fourth_setscreen(*fourth, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    for (std::uint16_t before = 4; before <= 41; ++before) {
        auto& previous = (before & 1U) ? a : b;
        auto& next = (before & 1U) ? b : a;
        const auto address = (before & 1U) ? 0x71100U : 0xb000U;
        const auto tick = eon::advance_deuteros_atari_state0_movement(
            *game, *payload, video, before, 0xb000, 0x71100, address, slots, previous, next, scratch, cache);
        assert(tick);
        compare_scripts(next);
        sync = eon::advance_deuteros_atari_state0_movement_setscreen(*tick, true, video);
        assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    }
    const auto old_slots = slots;
    auto corrupt = b;
    corrupt[105 * 160 + 64] ^= 1;
    assert(!eon::advance_deuteros_atari_state0_pass43(*game, *payload, video, slots, corrupt, a, scratch, cache));
    assert(slots == old_slots);
    const auto tick43 = eon::advance_deuteros_atari_state0_pass43(
        *game, *payload, video, slots, b, a, scratch, cache);
    assert(tick43 && tick43->frame_counter == 43 && tick43->screen_address == 0xb000);
    compare_scripts(a);
    const auto sw = [&](std::size_t i) { return (slots[i] << 8U) | slots[i + 1]; };
    const auto sl = [&](std::size_t i) { return (static_cast<std::uint32_t>(sw(i)) << 16U) | sw(i + 2); };
    assert(sw(4) == 103 && sw(6) == 3 && sw(8) == 0 && sl(16) == 0x27756);
    assert(sw(0x1c) == 121 && sw(0x1e) == 3 && sw(0x20) == 24 && sl(0x28) == 0x27410);
    assert(sw(2 * 0x18 + 8) == 38 && sw(3 * 0x18 + 8) == 38);
    assert(eon::to_hex(eon::sha256(a)) ==
        "2f56c1148096930d7b62acdd1ee421d4d6442d8972355b1338bb34430050f767");
    assert(!eon::advance_deuteros_atari_state0_pass43(*game, *payload, video, slots, b, a, scratch, cache));
    sync = eon::advance_deuteros_atari_state0_pass43_setscreen(*tick43, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    auto damaged = a;
    damaged[103 * 160 + 64] ^= 1;
    auto old_sprites = sprites;
    auto old_slots44 = slots;
    assert(!eon::advance_deuteros_atari_state0_pass44(*game, *payload, video, slots, sprites, damaged, b, scratch, cache));
    assert(sprites == old_sprites && slots == old_slots44);
    const auto tick44 = eon::advance_deuteros_atari_state0_pass44(*game, *payload, video, slots, sprites, a, b, scratch, cache);
    assert(tick44 && tick44->frame_counter == 44 && tick44->screen_address == 0x71100);
    assert(sprites[0] == payload->payload_read[0xc10]
        && sprites[1] == payload->payload_read[0xc11] && sprites[1] == 0xf8);
    compare_scripts(b);
    assert(sw(0) == 2 && sw(2) == 8 && sw(4) == 102 && sw(6) == 3 && sw(8) == 1 && sl(16) == 0x273a2 + 0x3c6);
    assert(sw(0x20) == 23 && sw(2 * 0x18 + 8) == 37);
    assert(eon::to_hex(eon::sha256(b)) == "4a493888a348979ecb5761a5522e681795ddfd64eb017bb380147e852066db56");
    sync = eon::advance_deuteros_atari_state0_pass44_setscreen(*tick44, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    const auto tick45 = eon::advance_deuteros_atari_state0_pass45_46(*game, *payload, video, 45, slots, b, a, scratch, cache);
    assert(tick45 && tick45->screen_address == 0xb000 && a == b);
    compare_scripts(a);
    assert(sw(8) == 0 && sw(0x20) == 22 && sw(2 * 0x18 + 8) == 36);
    sync = eon::advance_deuteros_atari_state0_pass45_46_setscreen(*tick45, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    auto damaged45 = a; damaged45[0] ^= 1;
    auto old45 = slots;
    assert(!eon::advance_deuteros_atari_state0_pass45_46(*game, *payload, video, 46, slots, damaged45, b, scratch, cache));
    assert(slots == old45);
    // $153b6 reads the word following opcode $03 as the wait.
    // $152be decrements it in the same pass.
    const auto source_word = [&](std::size_t offset) {
        return (static_cast<unsigned>(payload->payload_read[offset]) << 8U)
            | payload->payload_read[offset + 1];
    };
    assert(source_word(0x3ce) == 3 && source_word(0x3d0) == 1);
    const auto tick46 = eon::advance_deuteros_atari_state0_pass45_46(*game, *payload, video, 46, slots, a, b, scratch, cache);
    assert(tick46 && tick46->screen_address == 0x71100);
    compare_scripts(b);
    assert(sw(0) == 3 && sw(2) == 8 && sw(4) == 103 && sw(8) == 0 && sl(16) == 0x273a2 + 0x3d2);
    assert(sw(0x20) == 21 && sw(2 * 0x18 + 8) == 35);
    assert(eon::to_hex(eon::sha256(b)) == "34acebd6fd0a4744db5b816e2451a1de3e7d26f9f5597187ec506274c360fa5c");
    sync = eon::advance_deuteros_atari_state0_pass45_46_setscreen(*tick46, true, video);
    assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    return 0;
}
