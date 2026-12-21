#include "engine/deuteros_atari_psg_control.hpp"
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
        {9, 1, 0x3de00, true, 0x138ea});
    assert(payload);
    auto sound = eon::DeuterosAtariPsgControl::create(*game, *payload);
    assert(sound && sound->playing());
    assert(!eon::DeuterosAtariPsgControl::create(std::span(*game).first(10), *payload));
    std::vector<std::uint8_t> controls, fades;
    controls.reserve(7000 * 34);
    fades.reserve(7000 * 2);
    for (unsigned clock = 1; clock <= 7000; ++clock) {
        auto fading = *sound;
        fading.request_fade();
        unsigned steps = 0;
        while (fading.playing()) {
            assert(steps < 256);
            const auto still_playing = fading.fade_wait();
            assert(still_playing);
            ++steps;
        }
        assert(!fading.fade_wait());
        fades.push_back(static_cast<std::uint8_t>(steps >> 8U));
        fades.push_back(static_cast<std::uint8_t>(steps));
        assert(sound->tick_vbl());
        const auto snapshot = sound->control_snapshot();
        controls.insert(controls.end(), snapshot.begin(), snapshot.end());
    }
    // Independent original 68000 source execution, one VBL per tick.
    // Each fade starts from the original source state immediately before
    // that tick, using the original 12-unit (three VBL) wait.
    assert(eon::to_hex(eon::sha256(controls)) ==
        "97737519ebd4ceea1a7c5c3f539ec7c4396220a929a8947a5546268e976d09fa");
    assert(eon::to_hex(eon::sha256(fades)) ==
        "ae4854cfe9b996fceb6753199afecb835c03f691b9f89264cc628469a3fa7f18");
    assert(!sound->playing());
}
