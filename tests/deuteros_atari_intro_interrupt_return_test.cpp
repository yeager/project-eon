#include "engine/deuteros_atari_intro_interrupt_return.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto copied = eon::DeuterosAtariDisk(*disk).read_sectors(2, 0, 1, 9);
    const eon::DeuterosAtariIntroInterruptTrap trap{4, 10, 0, 0x2472, 0x1edc, 0x1ede,
        {0, 0x26, 0, 0, 0x1f, 0xa6}};
    // Firmware return and low-memory values are synthetic owned inputs.
    eon::DeuterosAtariIntroInterruptReturn receipt{4, 11, 0x1ede, 0x71100, true, true};
    auto branch = eon::advance_deuteros_atari_intro_interrupt_branch(copied, trap, receipt);
    assert(branch && branch->matched && branch->next_address == 0x1ef2);
    receipt.long_at_25f4 = 0;
    branch = eon::advance_deuteros_atari_intro_interrupt_branch(copied, trap, receipt);
    assert(branch && !branch->matched && branch->next_address == 0x1eea);
    receipt.returned = false;
    assert(!eon::advance_deuteros_atari_intro_interrupt_branch(copied, trap, receipt));
    receipt.returned = true;
    auto corrupt = copied;
    corrupt[0xde] ^= 1;
    assert(!eon::advance_deuteros_atari_intro_interrupt_branch(corrupt, trap, receipt));
}
