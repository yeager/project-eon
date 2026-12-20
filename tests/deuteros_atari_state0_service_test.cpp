#include "engine/deuteros_atari_state0_service.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc!=2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    // The copied second stage owns $25fc at entry. The static source is
    // zero; this does not establish a later transition to selector 1.
    constexpr std::size_t second_stage_offset = 0x4800;
    constexpr std::size_t selector_offset = second_stage_offset + (0x25fc - 0x1e00);
    assert(disk->size() >= selector_offset + 4);
    assert((*disk)[selector_offset] == 0 && (*disk)[selector_offset + 1] == 0
        && (*disk)[selector_offset + 2] == 0 && (*disk)[selector_offset + 3] == 0);
    eon::DeuterosAtariState0Policy policy{9,14,true,true};
    const auto result=eon::advance_deuteros_atari_state0(*disk,policy,9,13);
    assert(result && result->selected_word==0 && result->vector_address==0x1f1a
        && result->destination==0x13200 && result->byte_count==0x4800
        && result->return_target==0x13200 && result->reentry_stack==0x2478
        && result->reentry_dispatcher==0x1ec4 && result->completed_reads==4);
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,8,13));
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,9,14));
    policy.preserve_selector_across_supexec=false;
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,9,13));
    policy.preserve_selector_across_supexec=true;
    policy.allow_direct_verified_reads=false;
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,9,13));
    policy.allow_direct_verified_reads=true;
    auto modified=*disk;
    modified[0x4800]^=1;
    assert(!eon::advance_deuteros_atari_state0(modified,policy,9,13));
}
