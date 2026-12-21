#include "engine/millennium_dos_research_object_map_return.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto asset = [&](const char* hash) {
        return extract_verified_asset_by_sha256(argv[1],
            "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123", hash);
    };
    const auto game = asset("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = asset("1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(game && bank);
    constexpr std::uint16_t cs = 0x4000, bs = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-map-return-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < game->size(); ++i) put(cs, 0x100U + i, (*game)[i]);
    for (unsigned i = 0; i < bank->size(); ++i) put(bs, i, (*bank)[i]);
    assert(memory.apply(setup).accepted);
    setup = {"research-map-return-state", true, {}};
    put(cs, 0xda13, 5); put(cs, 0xda1e, 5); put(cs, 0x0116, 0); put(cs, 0x0117, 0x60);
    put(cs, 0x07d8, 0); put(cs, 0x07d9, 1); put(cs, 0x07f9, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.cx = 0xb01b; prior.next_instruction = 0x75f3;
    prior.f4_draw = {MillenniumDosF4DrawCall::complete, cs, 39, 0, 0, 0xb063};
    auto invalid = prior; invalid.cx = 0;
    assert(!begin_millennium_dos_research_object_map_return(*game, invalid, memory).accepted);
    const auto clear = begin_millennium_dos_research_object_map_return(*game, prior, memory);
    assert(clear.accepted && clear.checkpoint.next_instruction == 0x067b && clear.checkpoint.ax == 0x2f);
    assert(memory.apply(clear.effects).accepted);
    auto boundary = clear.checkpoint;
    // Locate the actual terminator of the admitted clear stream for the
    // return-boundary test. The stream renderer owns the intervening calls.
    unsigned end = boundary.helper_offset;
    while (end < bank->size() && (*bank)[end]) ++end;
    assert(end < bank->size());
    boundary.helper_offset = static_cast<std::uint16_t>(end);
    const auto returned = advance_millennium_dos_research_object_map_stream(*game, boundary, memory, {}, 0, nullptr);
    assert(returned.accepted && returned.checkpoint.next_instruction == 0x76e9
        && returned.checkpoint.next_target == 0x0b76);
    assert(memory.apply(returned.effects).accepted);
    const auto held = wait_millennium_dos_research_object_map_return(
        *game, returned.checkpoint, memory, MillenniumDosMouseState{0, 0, 1});
    assert(held && held->next_instruction == 0x76e9);
    const auto released = wait_millennium_dos_research_object_map_return(
        *game, returned.checkpoint, memory, MillenniumDosMouseState{0, 0, 0});
    assert(released && released->next_instruction == 0x76ec && released->next_target == 0x0bdf);
    auto shown = *released; shown.next_instruction = 0x76ef; shown.next_target = 0;
    assert(!finish_millennium_dos_research_object_map_return(*game, shown, memory));
    setup = {"research-map-return-cursor", true, {}};
    put(cs, 0x07d8, 1);
    assert(memory.apply(setup).accepted);
    const auto done = finish_millennium_dos_research_object_map_return(*game, shown, memory);
    assert(done && done->next_instruction == 0xd3d8 && done->next_target == 0x7bcb && !done->map_navigation);
}
