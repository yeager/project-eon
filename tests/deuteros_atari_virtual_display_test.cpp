#include "engine/deuteros_atari_virtual_display.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk && disk->size() == 737280);
    eon::DeuterosAtariRawRangeLoadPlan plan;
    plan.source_offset = 0x55800;
    plan.destination = 0xb000;
    plan.byte_count = 0x5e400;
    const auto bytes = std::span<const std::uint8_t>(*disk).subspan(plan.source_offset, plan.byte_count);
    const auto source = eon::parse_deuteros_atari_state1_display_service_boundary(bytes, plan);
    // Controlled virtual host state, not observed TOS state.
    eon::DeuterosAtariVirtualDisplay state;
    state.generation = 4;
    state.sequence = 7;
    state.logical_screen = state.physical_screen = 0x78000;
    state.palette[1] = 0x123;
    state.screen.resize(32000);
    assert(!eon::advance_deuteros_atari_virtual_display(bytes, plan, source, {4, 8, 1}, state));
    assert(!state.post_return && state.sequence == 7);
    const auto frame = eon::advance_deuteros_atari_virtual_display(bytes, plan, source, {4, 8, 0}, state);
    assert(frame && frame->partial && frame->records == 18);
    assert(state.eon_policy && state.sequence == 8 && state.resolution == 0 && state.post_return);
    assert(state.palette[0] == 0x777 && state.palette[15] == 0 && state.palette[1] == 0x123);
    assert(state.post_return->writes[1].value == 0 && state.post_return->writes[5].value == 0x78000);
    assert(!eon::advance_deuteros_atari_virtual_display(bytes, plan, source, {4, 9, 0}, state));
}
