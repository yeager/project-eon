#include "engine/deuteros_atari_display_return_service.hpp"
#include "engine/deuteros_atari_state1_checksum_service.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>
#include <span>
#include <vector>

int main(int argc, char** argv) {
    // The test receives the user-supplied outer archive. It is read only;
    // no original bytes are written to disk.
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk && disk->size()==737280);
    eon::DeuterosAtariRawRangeLoadPlan plan;
    plan.source_offset=0x55800;
    plan.destination=0xb000;
    plan.byte_count=0x5e400;
    const auto state=std::span<const std::uint8_t>(*disk).subspan(plan.source_offset,plan.byte_count);
    // Synthetic hardware inputs exercise the effect contract. They are
    // intentionally not claimed as original Atari observations.
    eon::DeuterosAtariDisplayReturnInputs input{7, 11, 0x123, 0x456, 0x123400, true};
    const auto effects=eon::deuteros_atari_display_return_effects(state,plan,input,7,10);
    assert(effects && effects->generation==7 && effects->sequence==11
        && effects->next_relative_offset==0x489fc);
    using Space=eon::DeuterosAtariDisplayWriteSpace;
    const auto& w=effects->writes;
    assert(w[0].space==Space::absolute && w[0].address==0x484 && w[0].width==1 && w[0].value==2);
    assert(w[1].space==Space::state1_relative && w[1].address==0x48a56 && w[1].value==0x123);
    assert(w[2].space==Space::state1_relative && w[2].address==0x48a58 && w[2].value==0x456);
    assert(w[3].address==0xffff8240U && w[3].value==0x777);
    assert(w[4].address==0xffff825eU && w[4].value==0);
    assert(w[5].space==Space::state1_relative && w[5].address==0x4854c
        && w[5].width==4 && w[5].value==0x123400);
    assert(!eon::deuteros_atari_display_return_effects(state,plan,input,8,10));
    assert(!eon::deuteros_atari_display_return_effects(state,plan,input,7,11));
    input.setscreen_returned=false;
    assert(!eon::deuteros_atari_display_return_effects(state,plan,input,7,10));
    input.setscreen_returned=true;
    auto modified=std::vector<std::uint8_t>(state.begin(),state.end());
    modified[0x489d8]^=1;
    assert(!eon::deuteros_atari_display_return_effects(modified,plan,input,7,10));

    eon::DeuterosAtariState1ChecksumEntry entry{7, 12, 0x48a20, true};
    const auto checksum=eon::advance_deuteros_atari_state1_checksum(state,plan,entry,7,11);
    assert(checksum && checksum->matched && checksum->checksum==0x7ae26af7U
        && checksum->next_relative_offset==0x48a42);
    assert(!eon::advance_deuteros_atari_state1_checksum(state,plan,entry,8,11));
    assert(!eon::advance_deuteros_atari_state1_checksum(state,plan,entry,7,12));
    entry.preceding_service_returned=false;
    assert(!eon::advance_deuteros_atari_state1_checksum(state,plan,entry,7,11));
    entry.preceding_service_returned=true;
    modified[0x489d8]^=1;
    modified[0x48006]^=1;
    const auto mismatch=eon::advance_deuteros_atari_state1_checksum(modified,plan,entry,7,11);
    assert(mismatch && !mismatch->matched && mismatch->next_relative_offset==0x48a5a);
    modified[0x48a20]^=1;
    assert(!eon::advance_deuteros_atari_state1_checksum(modified,plan,entry,7,11));

}
