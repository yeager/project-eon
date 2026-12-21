#include "engine/deuteros_atari_intro_raster.hpp"
#include "engine/deuteros_atari_intro_text.hpp"
#include "engine/deuteros_atari_intro_checksum.hpp"
#include "data/sha256.hpp"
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
    const auto state = std::span<const std::uint8_t>(*disk).subspan(plan.source_offset, plan.byte_count);
    const std::vector<std::uint8_t> blank(32000);
    const auto rendered = eon::raster_deuteros_atari_intro(state, plan, blank);
    const auto positions = eon::deuteros_atari_intro_text_positions(state);
    const auto overlay = eon::raster_deuteros_atari_intro(state, plan, blank, true);
    assert(positions && overlay && overlay->screen != blank);
    assert(overlay->screen != rendered->screen);
    auto corrupt = std::vector<std::uint8_t>(state.begin(), state.end());
    corrupt[0x4800f] ^= 1;
    assert(!eon::deuteros_atari_intro_text_positions(corrupt));
    assert(!eon::raster_deuteros_atari_intro(corrupt, plan, blank, true));
    const auto checksum = eon::inspect_deuteros_atari_intro_checksum(state, plan);
    assert(checksum && checksum->matches() && checksum->next_relative_offset == 0x48a42);
    assert(rendered && rendered->records == 18 && rendered->next_relative_offset == 0x48442);
    assert(eon::to_hex(eon::sha256(rendered->screen))
        == "d9260d69605b96b17c865337f5f34e487fa0d1362f6b6e63a071c7083996ceec");
    const std::vector<std::uint8_t> filled(32000, 0x55);
    const auto overlaid = eon::raster_deuteros_atari_intro(state, plan, filled);
    assert(overlaid);
    for (std::size_t i = 0; i < filled.size(); ++i)
        assert(overlaid->screen[i] == (filled[i] | rendered->screen[i]));
    assert(!eon::raster_deuteros_atari_intro(state, plan, std::span(blank).first(31999)));
    auto modified = std::vector<std::uint8_t>(state.begin(), state.end());
    modified[0x48006] ^= 1;
    const auto changed_checksum = eon::inspect_deuteros_atari_intro_checksum(modified, plan);
    assert(changed_checksum && !changed_checksum->matches()
        && changed_checksum->next_relative_offset == 0x48a5a);
    modified[0x48006] ^= 1;
    modified[0x489fc] ^= 1;
    assert(!eon::inspect_deuteros_atari_intro_checksum(modified, plan));
    modified[0x489fc] ^= 1;
    for (const auto offset : {0x48006, 0x48442, 0x48550}) {
        modified[offset] ^= 1;
        assert(!eon::raster_deuteros_atari_intro(modified, plan, blank));
        modified[offset] ^= 1;
    }
    ++plan.destination;
    assert(!eon::raster_deuteros_atari_intro(state, plan, blank));
}
