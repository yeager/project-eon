#include "engine/millennium_dos_target_preview.hpp"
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
    NativeRuntimeEffectBatch setup{"target-preview-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < 0x35; ++i) put(0xb839U + i, (*game)[0xb739U + i]);
    put(0x75ae, 4); put(0x75ac, 0x34); put(0x75ad, 0x12); put(0x75a8, 2);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.next_instruction = 0xb839;
    const auto begin = begin_millennium_dos_target_preview(*game, prior, memory);
    assert(begin.accepted && begin.checkpoint.next_target == 0xef7);
    assert(memory.apply(begin.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x740f) == 4);
    assert(memory.read_dos_owned_byte(cs, 0x7410) == 0x34);
    assert(memory.read_dos_owned_byte(cs, 0x75ac) == 0x6e);
    assert(!finish_millennium_dos_target_preview(*game, begin.checkpoint, memory, false).accepted);
    const auto finish = finish_millennium_dos_target_preview(*game, begin.checkpoint, memory, true);
    assert(finish.accepted && finish.checkpoint.next_instruction == 0xb86e);
    assert(memory.apply(finish.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 0);
    setup = {"target-cursor-fixture", true, {}};
    for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0xae28U, 0x12U}, {0x0b1bU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start - 0x100U + i]);
    put(0x07d8, 0);
    assert(memory.apply(setup).accepted);
    auto returned = finish.checkpoint;
    returned.next_instruction = 0xb891;
    const auto cursor = advance_millennium_dos_target_cursor(*game, returned, memory);
    assert(cursor.accepted && cursor.checkpoint.next_instruction == 0xb894);
    assert(memory.apply(cursor.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07e4) == 0x6e);
    assert(memory.read_dos_owned_byte(cs, 0x07e5) == 2);
    setup = {"target-dispatch-fixture", true, {}};
    for (unsigned i = 0; i < 0x12; ++i) put(0x76d7U + i, (*game)[0x75d7U + i]);
    for (unsigned i = 0; i < 0x20; ++i) put(0xb86eU + i, (*game)[0xb76eU + i]);
    put(0x75ae, 3);
    assert(memory.apply(setup).accepted);
    NativeRuntimeEffectBatch stack{"target-stack-fixture", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 0x100}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0xffff}}};
    assert(memory.apply(stack).accepted);
    auto dispatch = finish.checkpoint;
    dispatch.next_instruction = 0x76e8; dispatch.next_target = 0xb886;
    const auto callback = enter_millennium_dos_target_callback(*game, dispatch, memory, 0x6000, 0x102);
    assert(callback.accepted && callback.checkpoint.next_target == 0x4bf7);
    assert(memory.apply(callback.effects).accepted);
    assert(memory.read_dos_owned_byte(0x6000, 0x100) == 0);
    dispatch.next_target = 0xb88a;
    assert(!enter_millennium_dos_target_callback(*game, dispatch, memory, 0x6000, 0x102).accepted);
    prior.next_instruction = 0xb838;
    assert(!begin_millennium_dos_target_preview(*game, prior, memory).accepted);
}
