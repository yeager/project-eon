#include "engine/millennium_dos_f4_right_cancel.hpp"

#include <cassert>

void test_millennium_dos_f4_right_cancel(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-right-cancel-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xba77U, 0x52U}, {0x09faU, 0x51U},
             {0x9ebcU, 0x12U}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07f9, 0); put(0x07d9, 1); put(0xda13, 7); put(0xda1e, 9);
    put(0x9726, 12); put(0x9727, 0); put(0xd0c7, 0); put(0xd0c8, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = segment; prior.eon_owned = true;
    prior.f4_draw.call = MillenniumDosF4DrawCall::complete;
    prior.f4_saved_segment = 0x7000;
    prior.next_instruction = 0x760f; prior.next_target = 0xba77;
    MillenniumDosMouseState mouse{};
    mouse.buttons = 1;
    assert(!begin_millennium_dos_f4_right_cancel(game, prior, memory, mouse).accepted);
    mouse.buttons = 3;
    assert(!begin_millennium_dos_f4_right_cancel(game, prior, memory, mouse).accepted);
    mouse.buttons = 2;
    const auto cancel = begin_millennium_dos_f4_right_cancel(game, prior, memory, mouse);
    assert(cancel.accepted && cancel.checkpoint.f4_cancel_phase == 1
        && cancel.checkpoint.next_instruction == 0x9ebf && cancel.checkpoint.next_target == 0x0bd7);
    assert(memory.apply(cancel.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x9726) == 0);
    assert(memory.read_dos_owned_byte(segment, 0x9727) == 0);
    prior.f4_saved_segment = 0;
    assert(!begin_millennium_dos_f4_right_cancel(game, prior, memory, mouse).accepted);
}
