#include "engine/millennium_dos_colony_allocation.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-allocation-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0xb509; at < 0xb536; ++at) put(at, (*game)[at - 0x100U]);
    put(0x2aa6 + 7, 0x65); put(0xda26, 1); put(0xda3b, 1); put(0xda3c, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xb529;
    const auto step = advance_millennium_dos_colony_allocation_count(*game, memory, prior, 0x2aa6);
    assert(step.accepted && step.checkpoint.next_instruction == 0xb536 && step.checkpoint.ax == 2);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda26) == 2);
    assert(memory.read_dos_owned_byte(cs, 0xda3b) == 1);
    assert(memory.read_dos_owned_byte(cs, 0xda3c) == 0);
    assert(!advance_millennium_dos_colony_allocation_count(*game, memory, prior, 0x2aa7).accepted);
    auto detached = prior;
    detached = prior; detached.original_execution_observed = true;
    assert(!advance_millennium_dos_colony_allocation_count(*game, memory, detached, 0x2aa6).accepted);
    auto damaged = *game; damaged[0] ^= 1U;
    assert(!advance_millennium_dos_colony_allocation_count(damaged, memory, prior, 0x2aa6).accepted);
    setup = {"colony-allocation-limit", true, {}};
    put(0xda26, 28); assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_colony_allocation_count(*game, memory, prior, 0x2aa6).accepted);
}
