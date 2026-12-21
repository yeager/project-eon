#include "engine/millennium_dos_map_input_alias.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"map-input-alias-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU},
        {0x75afU, 0x19U}, {0xafddU, 3U}, {0x7610U, 0xbfU}, {0x75c8U, 0x2bU},
        {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0xda1eU, 7U}, {0x07f9U, 0U}, {0x07d9U, 1U},
        {0x07daU, 0xa0U}, {0x07dbU, 0U}, {0x07dcU, 150U}, {0x07ddU, 0U},
        {0x07e2U, 0U}, {0x07e3U, 0U}, {0x07e4U, 0x6eU}, {0x07e5U, 2U},
        {0x07e6U, 0x88U}, {0x07e7U, 0U}, {0x07e8U, 0xbcU}, {0x07e9U, 0U},
        {0xda3aU, 0U}, {0x75a8U, 0U}, {0x75aeU, 0U}, {0x75aaU, 0x86U}, {0x75abU, 0xb8U}})
        put(at, static_cast<std::uint8_t>(value));
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xd3d5; prior.next_target = 0x7601;
    const auto dispatch = dispatch_millennium_dos_game_state(*game, prior, memory);
    assert(dispatch.accepted && dispatch.checkpoint.next_instruction == 0x760f
        && dispatch.checkpoint.next_target == 0x7610 && dispatch.checkpoint.ax == 0xafdd);
    const auto click = advance_millennium_dos_map_input_idle(
        *game, dispatch.checkpoint, memory, MillenniumDosMouseState{320, 150, 1});
    assert(click.accepted && click.checkpoint.next_instruction == 0x76dc
        && click.checkpoint.next_target == 0x0bd7 && click.checkpoint.cx == 0xb886);
    NativeRuntimeEffectBatch corrupt{"map-input-alias-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xafdd}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(corrupt).accepted);
    assert(!dispatch_millennium_dos_game_state(*game, prior, memory).accepted);
}
