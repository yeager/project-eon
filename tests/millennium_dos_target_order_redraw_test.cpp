#include "engine/millennium_dos_target_order_redraw.hpp"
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
    constexpr std::uint16_t cs = 0x4000, pool = 0x5000, object = 0x54;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"target-order-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0xb0c0U, 0x41U},
             {0xb269U, 0x0fU}, {0xae89U, 0x37U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
    word(cs, 0x112, 4); word(cs, 0x114, pool);
    put(cs, 0xda1e, 7);
    for (unsigned at : {0x740fU, 0x7410U, 0x7411U, 0x7412U,
             0x75aeU, 0x75acU, 0x75adU, 0x75a8U}) put(cs, at, 0);
    word(cs, 0xda2a, object); word(cs, 0xada6, 9);
    word(cs, 0xada8, 0x1234); word(cs, 0xadaa, 0x5678);
    put(cs, 0xda39, 0);
    put(pool, object, 6); put(pool, object + 0x0e, 17);
    word(pool, object + 0x1a, 3);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0xb8ac;
    const auto confirm = finish_millennium_dos_target_confirmation(*game, memory, prior, pool);
    assert(confirm.accepted && confirm.checkpoint.next_instruction == 0xb0fe);
    assert(memory.apply(confirm.effects).accepted);
    const auto step = begin_millennium_dos_target_order_redraw(*game, memory, confirm.checkpoint);
    assert(step.accepted && step.checkpoint.next_instruction == 0xaebd
        && step.checkpoint.next_target == 0x0666 && step.checkpoint.ax == 0x3b
        && step.checkpoint.si == object && step.checkpoint.cx == 0x0309);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda39) == 17);
    auto detached = confirm.checkpoint;
    detached.next_instruction = 0xb269;
    assert(!begin_millennium_dos_target_order_redraw(*game, memory, detached).accepted);
    NativeRuntimeEffectBatch corrupt{"target-order-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, pool, object + 0x1a},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 6}}};
    assert(memory.apply(corrupt).accepted);
    assert(!begin_millennium_dos_target_order_redraw(*game, memory, confirm.checkpoint).accepted);
}
