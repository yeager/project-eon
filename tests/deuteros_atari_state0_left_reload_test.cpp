#include "engine/deuteros_atari_state0_left_reload.hpp"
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
    const auto left = eon::project_atari_post_wait_dispatch(*game, 194, 1, 0, false);
    const auto right = eon::project_atari_post_wait_dispatch(*game, 194, 3, 0, false);
    assert(left && left->address == 0x13a96 && right && right->address == 0x139c8);
    const auto selected = eon::select_atari_state0_left(*game, *payload, *left, 194, 0, false, *disk);
    assert(selected && selected->loader_selection == 5 && selected->boot_signature == 0x4452f018);
    assert(!eon::select_atari_state0_left(*game, *payload, *right, 194, 0, false, *disk));
    assert(!eon::select_atari_state0_left(*game, *payload, *left, 195, 0, false, *disk));
    assert(!eon::select_atari_state0_left(*game, *payload, *left, 194, 1, false, *disk));
    assert(!eon::select_atari_state0_left(*game, *payload, *left, 194, 0, true, *disk));
    // Distinct source bytes exercise the copy direction. This is a test
    // fixture for live RAM ownership, not a reconstruction of its contents.
    auto workspace = eon::read_deuteros_atari_physical_raw_range(*disk, 0x9000, 0x9600);
    const auto first = eon::read_deuteros_atari_physical_raw_range(*disk, 0x55800, 0xb400);
    const auto second = eon::read_deuteros_atari_physical_raw_range(*disk, 0x60c00, 0x4c800);
    assert(workspace && first && second);
    workspace->resize(0x9392);
    assert(!std::equal(workspace->begin(), workspace->end(), first->begin() + 6));
    assert(!eon::reload_atari_state0_left(*disk, *selected, 0xb000, 0x71100, {}));
    assert(!eon::reload_atari_state0_left(*disk, *selected, 0xb000, 0x71100,
        std::span(*workspace).first(0x9391)));
    const auto result = eon::reload_atari_state0_left(*disk, *selected, 0xb000, 0x71100, *workspace);
    assert(result && result->generation == 9 && result->incoming_d0 == 5);
    assert(result->stop_before_address == 0xb000 && result->floppy_reads == 78);
    assert(result->intermediate_copy_bytes == 0x9392 && result->intro_memory.size() == 0x57c00);
    assert(result->intro_memory[0] == 0x4e && result->intro_memory[1] == 0xf9);
    assert(std::equal(workspace->begin(), workspace->end(), result->intro_memory.begin() + 6));
    assert(std::equal(first->begin() + 0x9398, first->end(),
        result->intro_memory.begin() + 0x9398));
    assert(std::equal(second->begin(), second->end(), result->intro_memory.begin() + 0xb400));
    assert(result->intro_memory[0x170fe - 0xb000] == 0x33);
    assert(!eon::reload_atari_state0_left(*disk, *selected, 0xb000, 0xb000, *workspace));
    auto invalid = *selected;
    invalid.loader_selection = 1;
    assert(!eon::reload_atari_state0_left(*disk, invalid, 0xb000, 0x71100, *workspace));
    auto damaged = *disk;
    damaged[0x3fc] ^= 1;
    assert(!eon::select_atari_state0_left(*game, *payload, *left, 194, 0, false, damaged));
    assert(!eon::reload_atari_state0_left(damaged, *selected, 0xb000, 0x71100, *workspace));
}
