#include "engine/millennium_dos_target_map_restore.hpp"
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
    constexpr std::uint16_t cs = 0x4000, ss = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"target-map-restore-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xb839U, 0x35U}, {0xb886U, 0x2eU}, {0xae28U, 0x12U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0xda13U, 1U}, {0xda1eU, 0U}, {0x07d8U, 0U},
             {0x740fU, 3U}, {0x7410U, 0x34U}, {0x7411U, 0x12U}, {0x7412U, 5U}})
        put(cs, at, static_cast<std::uint8_t>(value));
    for (unsigned at : {0x75aeU, 0x75acU, 0x75adU, 0x75a8U}) put(cs, at, 0);
    put(ss, 0x100, 0); put(ss, 0x101, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.next_instruction = 0xb891;
    assert(!restore_millennium_dos_target_map(*game, prior, memory, ss, 0x100, false).accepted);
    auto step = restore_millennium_dos_target_map(*game, prior, memory, ss, 0x100, true);
    assert(step.accepted && step.checkpoint.ax == 0 && step.checkpoint.next_instruction == 0xb8ac);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x75ae) == 3);
    assert(memory.read_dos_owned_byte(cs, 0x75ac) == 0x34);
    assert(memory.read_dos_owned_byte(cs, 0x75ad) == 0x12);
    assert(memory.read_dos_owned_byte(cs, 0x75a8) == 5);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 7);
    assert(!restore_millennium_dos_target_map(*game, prior, memory, ss, 0x100, true).accepted);
}
