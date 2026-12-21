#include "engine/deuteros_atari_post_wait_first_frame.hpp"
#include "engine/deuteros_atari_post_wait_general_script.hpp"
#include "engine/deuteros_atari_post_wait_general_renderer.hpp"
#include "engine/deuteros_atari_state0_wait_frame.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto game = eon::read_deuteros_atari_physical_raw_range(*disk, 0x4800, 0x4800);
    assert(game);
    const auto initial = eon::read_deuteros_atari_state0_initial_payload(*game, *disk,
        {9, 0, 0x16800, true, 0x138ea});
    const auto payload = eon::read_deuteros_atari_state0_initial_payload(*game, *disk,
        {9, 1, 0x3de00, true, 0x138ea});
    assert(initial && payload);
    const auto text = eon::project_deuteros_atari_wait_text(*game, initial->payload_read, *disk, "en", {});
    assert(text);
    eon::DeuterosAtariVirtualPaletteMemory palette; palette.generation = 9;
    std::copy_n(game->begin() + 0x1e2e, palette.objects.size(), palette.objects.begin());
    const auto trap = eon::advance_deuteros_atari_state0_palette_header(*initial, palette);
    assert(trap && eon::complete_deuteros_atari_state0_palette_xbios6(*initial, *trap, true, palette));
    eon::DeuterosAtariVirtualVbl vbl; vbl.generation = 9; vbl.queue_address = 0x9000;
    const auto installed = eon::advance_deuteros_atari_state0_vbl(*game, *initial, *trap, true, 42, palette, vbl);
    assert(installed);
    std::array<std::uint8_t, 0x60> original_slots{};
    std::copy_n(palette.objects.begin()+2, original_slots.size(), original_slots.begin());
    std::array<std::uint8_t, 32000> scratch{}, screen{};
    eon::DeuterosAtariSpriteCache cache;
    assert(eon::advance_deuteros_atari_state0_first_frame(
        *game, *initial, *installed, vbl, palette, 0, 0xb000, 0x71100, 0xb000, original_slots, screen));
    std::uint8_t gate = 0;
    for (unsigned pass = 2; pass <= 81; ++pass) {
        const auto effects = eon::advance_deuteros_atari_state0_scripts(*initial, original_slots);
        assert(effects);
        for (std::size_t n = 0; n < effects->count; ++n)
            if (effects->entries[n].kind == eon::AtariState0ScriptEffectKind::set_gate) gate = 1;
        assert(eon::render_deuteros_atari_state0_general(*initial, original_slots, scratch, cache, screen));
    }
    eon::DeuterosAtariState0VirtualVideo video;
    video.generation = 9; video.setscreen_applied = true;
    video.logical_screen = video.physical_screen = 0xb000;
    for (unsigned pass = 82; pass <= 83; ++pass) {
        const auto frame = eon::advance_deuteros_atari_state0_wait_frame(*game, *initial, video,
            pass, 0x100, pass, *text, original_slots, scratch, cache, gate, screen);
        assert(frame);
        const auto sync = eon::advance_deuteros_atari_state0_wait_setscreen(frame->tick, video);
        assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
    }
    std::array<std::uint8_t, 6 * 0x18> slots{};
    std::copy(original_slots.begin(), original_slots.end(), slots.begin());
    std::copy_n(palette.objects.begin()+2+original_slots.size(), slots.size()-original_slots.size(),
                slots.begin()+original_slots.size());
    assert(eon::project_atari_post_wait_first_frame(*payload, true, 84, 0xb000, 0x71100, 0xb000, slots, screen));
    std::array<std::uint8_t, 32000> post_scratch{};
    eon::DeuterosAtariSpriteCache post_cache;
    eon::AtariPostWaitSavedBackground saved;
    std::string hashes;
    for (unsigned clock = 1; clock <= 7000; ++clock) {
        const auto effects = eon::advance_post_wait_scripts(*payload, slots, static_cast<std::uint16_t>(clock));
        assert(effects && effects->count <= 1);
        std::string offset = "-";
        if (effects->count) {
            assert(effects->entries[0].kind == eon::AtariPostWaitScriptEffectKind::palette);
            offset = std::to_string(0x1f4cU + effects->entries[0].first * 32U);
        }
        assert(eon::render_atari_post_wait_general(*payload, slots, post_scratch, post_cache, saved, screen));
        hashes += std::to_string(clock) + " " + eon::to_hex(eon::sha256(slots)) + " "
            + eon::to_hex(eon::sha256(screen)) + " " + offset + "\n";
    }
    // Independent source CPU trace of all slots, raster and palette events.
    const auto digest = eon::sha256(std::span(reinterpret_cast<const std::uint8_t*>(hashes.data()), hashes.size()));
    assert(eon::to_hex(digest) == "b39a5b136ef1566ca3117768a662e268c780db9dea911d1327387b3279e92479");
}
