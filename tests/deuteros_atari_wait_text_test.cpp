#include "engine/deuteros_atari_state0_wait_text.hpp"
#include "engine/deuteros_atari_state0_initial_payload.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 3 || !std::filesystem::exists(argv[1]) || !std::filesystem::is_directory(argv[2])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto game = eon::read_deuteros_atari_physical_raw_range(*disk, 0x4800, 0x4800);
    assert(game);
    const auto payload = eon::read_deuteros_atari_state0_initial_payload(*game, *disk,
        {9, 0, 0x16800, true, 0x138ea});
    assert(payload);
    const auto english = eon::project_deuteros_atari_wait_text(*game, payload->payload_read, *disk, "en", {});
    assert(english && english->id == "deuteros.atari.prompt.please-wait"
        && english->x == 15 && english->y == 48 && english->foreground == 1 && english->background == 0);
    std::array<std::uint8_t, 32000> screen{};
    assert(eon::draw_deuteros_atari_wait_original(*game, *english, screen));
    // Independent 68000 execution of $14500 against the supplied source.
    assert(eon::to_hex(eon::sha256(screen)) == "c7ae489ab26ffce60a2c932d34fc180e2be100f9a8a8ca7b7117a99e7b16921a");
    auto cleared = screen;
    assert(eon::clear_deuteros_atari_wait_cells(*game, *english, cleared));
    assert((cleared == std::array<std::uint8_t, 32000>{}));
    for (const auto language : eon::supported_launcher_languages()) {
        if (language == "en") continue;
        const auto catalog = eon::Translator::from_po_file(std::filesystem::path(argv[2]) / (std::string(language) + ".po"));
        assert(catalog.has_translation("please wait"));
        const auto localized = eon::project_deuteros_atari_wait_text(
            *game, payload->payload_read, *disk, language, catalog);
        assert(localized && localized->id == english->id
            && localized->displayed_text == catalog.translate("please wait"));
        if (language == "sv") assert(localized->displayed_text == "Vänta, tack");
    }
    auto corrupted = *disk;
    corrupted[0] ^= 1;
    assert(!eon::project_deuteros_atari_wait_text(*game, payload->payload_read, corrupted, "en", {}));
    auto damaged_payload = payload->payload_read;
    damaged_payload[0xb45] ^= 1;
    assert(!eon::project_deuteros_atari_wait_text(*game, damaged_payload, *disk, "en", {}));
    auto unsupported = *english;
    unsupported.displayed_text = "\xc3\xa5";
    const auto unchanged = screen;
    assert(!eon::draw_deuteros_atari_wait_original(*game, unsupported, screen) && screen == unchanged);
}
