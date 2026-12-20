#include "engine/deuteros_atari_intro_screen_reset.hpp"
#include "data/deuteros_atari_boot.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    auto copied = eon::DeuterosAtariDisk(*disk).read_sectors(2, 0, 1, 9);
    const eon::DeuterosAtariIntroInterruptBranch branch{4, 11, 0x1eea, false};
    eon::DeuterosAtariIntroResetMemory memory{4, 12, 0x2472, 0x2400, 0x2478,
        0x71100, 0x79000, true, true, true};
    const auto reset = eon::prepare_deuteros_atari_intro_screen_reset(copied, branch, memory);
    assert(reset && reset->sp == 0x2462 && reset->clear_begin == 0x71100
        && reset->clear_size == 0x7d00 && reset->next_a0 == 0x78e00);
    assert(reset->low_address == 0x25f4 && reset->low_value == 0x71100);
    assert(reset->stack_writes[0].address == 0x246e && reset->stack_writes[0].value == 0x1eee);
    assert(reset->stack_writes[4].address == 0x2462 && reset->stack_writes[4].value == 5);
    assert(reset->trap == 14 && reset->selector == 5 && reset->trap_address == 0x2624);
    memory.screen_writable = false;
    assert(!eon::prepare_deuteros_atari_intro_screen_reset(copied, branch, memory));
    memory.screen_writable = true; memory.screen_end = 0x78dff;
    assert(!eon::prepare_deuteros_atari_intro_screen_reset(copied, branch, memory));
    memory.screen_end = 0x79000; copied[0x800] ^= 1;
    assert(!eon::prepare_deuteros_atari_intro_screen_reset(copied, branch, memory));
}
