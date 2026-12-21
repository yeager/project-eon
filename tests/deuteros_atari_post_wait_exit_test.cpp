#include "engine/deuteros_atari_post_wait_reload.hpp"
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
    assert(!eon::dispatch_atari_post_wait_exit(*game, *payload, 193, 2, 0, 1, false, false));
    assert(!eon::dispatch_atari_post_wait_exit(*game, *payload, 194, 0, 0, 1, false, false));
    assert(!eon::dispatch_atari_post_wait_exit(*game, *payload, 194, 2, 0, 0, false, false));
    assert(!eon::dispatch_atari_post_wait_exit(*game, *payload, 194, 2, 0, 1, true, false));
    const auto right = eon::dispatch_atari_post_wait_exit(*game, *payload, 194, 3, 0, 1, false, false);
    const auto left = eon::dispatch_atari_post_wait_exit(*game, *payload, 194, 1, 0, 1, false, false);
    const auto latched = eon::dispatch_atari_post_wait_exit(*game, *payload, 194, 0, 1, 1, false, false);
    assert(right && right->branch == 0x139c8 && left && left->branch == 0x13a96 && latched);
    // Palette hashes from the original 68000 fade callback.
    struct Case { unsigned steps; std::size_t palette_offset; const char* hash; };
    for (const auto& test : {
        Case{4, 0x214c, "30cc8ae7a5747f430665dd86be63d8db73836511ebedf6f2688c8bc598a12e25"},
        Case{3, 0x228c, "65485ae8f7051c3d5fc74f94347554fac08a521aaeaadd7216a8b4906df2c5ff"},
        Case{2, 0x228c, "7591b6972f01a2b635631ccdf27123467f8d49d36a39d4b837f1b3581e943358"},
        Case{1, 0x228c, "10894c9b1483bbba98fddd4c2296292246a4bc15a378221683b2ca87c263792c"},
        Case{0, 0x228c, "4a3e257e3a48f3f8638c1fc4a5573cffd493fb4b1c1711689c3bd18840e47e93"}}) {
        std::array<std::uint16_t, 16> palette{};
        for (unsigned i = 0; i < 16; ++i) {
            const auto at = test.palette_offset + i * 2;
            palette[i] = static_cast<std::uint16_t>((payload->payload_read[at] << 8U)
                | payload->payload_read[at+1]);
        }
        std::array<std::uint8_t, 4> sound{1, 1, 1, 1};
        if (test.steps) sound[test.steps - 1] = 0;
        std::array<std::uint8_t, 32000> screen;
        screen.fill(0x55);
        const eon::AtariPostWaitExitServices services{9, 1000, 0x14a8e, 0x1234,
            test.steps != 0, std::span(sound).first(test.steps)};
        const auto exit = eon::project_atari_post_wait_exit(*right, services, palette, screen);
        assert(exit && exit->fade_steps == test.steps && exit->clock_200hz_after == 1004 + 12 * test.steps);
        assert(exit->restored_ikbd_vector == 0x1234 && exit->ikbd_command == 0x80);
        assert(std::all_of(screen.begin(), screen.end(), [](auto byte) { return byte == 0; }));
        std::array<std::uint8_t, 32> encoded{};
        for (unsigned i = 0; i < 16; ++i) {
            encoded[i*2] = static_cast<std::uint8_t>(exit->palette[i] >> 8U);
            encoded[i*2+1] = static_cast<std::uint8_t>(exit->palette[i]);
        }
        assert(eon::to_hex(eon::sha256(encoded)) == test.hash);
        const auto reload = eon::reload_atari_post_wait_intro(*disk, *exit, 0xb000, 0x71100);
        assert(reload && reload->floppy_reads == 84 && reload->intro.size() == 0x5e600);
        assert(reload->stop_before_address == 0xb000 && reload->loader_magic == 0x850382ea);
        assert(!eon::reload_atari_post_wait_intro(*disk, *exit, 0xb000, 0xb000));
    }
    std::array<std::uint8_t, 32000> screen;
    screen.fill(0x55);
    std::array<std::uint16_t, 16> palette{};
    const std::array<std::uint8_t, 2> invalid{0, 0};
    assert(!eon::project_atari_post_wait_exit(*left,
        {9, 1000, 0x14a8e, 0x1234, true, invalid}, palette, screen));
    assert(screen[0] == 0x55 && screen.back() == 0x55);
    const auto wrapped = eon::project_atari_post_wait_exit(*left,
        {9, UINT32_MAX - 3U, 0x14a8e, 0x1234, false, {}}, palette, screen);
    assert(wrapped && wrapped->clock_200hz_after == 0);
}
