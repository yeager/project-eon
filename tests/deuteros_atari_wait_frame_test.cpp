#include "engine/deuteros_atari_state0_wait_frame.hpp"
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
    const auto payload = eon::read_deuteros_atari_state0_initial_payload(*game, *disk,
        {9, 0, 0x16800, true, 0x138ea});
    assert(payload);
    const auto text = eon::project_deuteros_atari_wait_text(*game, payload->payload_read, *disk, "en", {});
    assert(text);
    eon::DeuterosAtariVirtualPaletteMemory palette; palette.generation = 9;
    const auto trap = eon::advance_deuteros_atari_state0_palette_header(*payload, palette);
    assert(trap && eon::complete_deuteros_atari_state0_palette_xbios6(*payload, *trap, true, palette));
    eon::DeuterosAtariVirtualVbl vbl; vbl.generation = 9; vbl.queue_address = 0x9000;
    const auto installed = eon::advance_deuteros_atari_state0_vbl(*game, *payload, *trap, true, 42, palette, vbl);
    assert(installed);
    std::array<std::uint8_t, 0x60> slots{};
    std::array<std::uint8_t, 32000> scratch{}, screen{};
    eon::DeuterosAtariSpriteCache cache;
    assert(eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *installed, vbl, palette, 0, 0xb000, 0x71100, 0xb000, slots, screen));
    std::uint8_t gate = 0;
    for (unsigned pass = 2; pass <= 81; ++pass) {
        const auto effects = eon::advance_deuteros_atari_state0_scripts(*payload, slots);
        assert(effects);
        for (std::size_t n = 0; n < effects->count; ++n)
            if (effects->entries[n].kind == eon::AtariState0ScriptEffectKind::set_gate) gate = 1;
        assert(eon::render_deuteros_atari_state0_general(*payload, slots, scratch, cache, screen));
    }
    assert(gate == 1);
    for (const bool early : {false, true}) {
        auto s = slots; auto work = scratch; auto c = cache; auto g = gate;
        eon::DeuterosAtariState0VirtualVideo video;
        video.generation = 9; video.setscreen_applied = true;
        video.logical_screen = video.physical_screen = 0xb000;
        const auto saved = s;
        assert(!eon::advance_deuteros_atari_state0_wait_frame(*game, *payload, video,
            82, 0x200, 82, *text, s, work, c, g, screen));
        assert(s == saved && g == gate && work == scratch);
        for (unsigned pass = 82; pass <= 83; ++pass) {
            const auto frame = eon::advance_deuteros_atari_state0_wait_frame(*game, *payload, video,
                pass, (early || pass == 83) ? 0x100 : 0, static_cast<std::uint16_t>(pass),
                *text, s, work, c, g, screen);
            assert(frame && frame->text_visible == early);
            const auto sync = eon::advance_deuteros_atari_state0_wait_setscreen(frame->tick, video);
            assert(sync && eon::complete_deuteros_atari_state0_vsync(*sync, true, video));
            // Independent 68000 execution, including the one-shot slot mutation.
            const auto slot_hash = pass == 82
                ? (early ? "1c1198bca8b8c5e0f88bea7895ad8aa91f13eea1559606db87ef9a808b8bcd6f" : "607fa3550620a4d89aa3d15e589b728cb0deb58fa2d41fc729e566820ef6e839")
                : (early ? "e5cd5f19104d1e3b17f66b63dae07f081c560250b8641c0cb4252d9abf2cd833" : "05f01b0ac5e64b808a8bbb3bec9aae71b8f8861a4a20ba56b70df12c6720600e");
            assert(eon::to_hex(eon::sha256(s)) == slot_hash);
            assert(eon::to_hex(eon::sha256(screen)) == (early
                ? "6f36748aed3f289d1ef5700a3a34beb7643851cc7ca98a681c36a3a1778cbd5d"
                : "8435c71a4481531c21ee8bd126cb21770f40dcb46be2f46bb449baa8a743a3d6"));
        }
        assert(g == 0);
    }
}
