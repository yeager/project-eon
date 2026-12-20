#include "engine/millennium_dos_target_confirmation.hpp"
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
    constexpr std::uint16_t cs = 0x4000, commands = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"target-confirm-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, end] : {std::pair{0xb886U, 0xb8b4U}, {0xb0c0U, 0xb0feU}})
        for (unsigned at = start; at < end; ++at) put(cs, at, (*game)[at - 0x100U]);
    put(cs, 0x114, 0); put(cs, 0x115, 0x50); put(cs, 0xda1e, 7);
    for (unsigned at : {0x740fU, 0x7410U, 0x7411U, 0x7412U,
                        0x75aeU, 0x75acU, 0x75adU, 0x75a8U}) put(cs, at, 0);
    put(cs, 0xda2a, 0); put(cs, 0xda2b, 1);
    put(cs, 0xada8, 0x34); put(cs, 0xada9, 0x12);
    put(cs, 0xadaa, 0x78); put(cs, 0xadab, 0x56);
    put(cs, 0xada6, 9); put(cs, 0xada7, 0);
    put(commands, 0x11a, 3); put(commands, 0x10e, 9);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xb8ac;
    prior.ax = 1;
    auto step = finish_millennium_dos_target_confirmation(*game, memory, prior, commands);
    assert(step.accepted && step.checkpoint.next_instruction == 0xb8b3 && step.effects.effects.empty());
    prior.ax = 0;
    step = finish_millennium_dos_target_confirmation(*game, memory, prior, commands);
    assert(step.accepted && step.checkpoint.next_instruction == 0xb0fe);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(commands, 0x110) == 0x34);
    assert(memory.read_dos_owned_byte(commands, 0x113) == 0x56);
    assert(memory.read_dos_owned_byte(commands, 0x11a) == 3);
    assert(memory.read_dos_owned_byte(commands, 0x10f) == 9);
    prior.ax = 2;
    assert(!finish_millennium_dos_target_confirmation(*game, memory, prior, commands).accepted);
}
