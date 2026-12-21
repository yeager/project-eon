#include "engine/millennium_dos_resource_status_prefix.hpp"
#include <cassert>

void test_millennium_dos_resource_status_prefix(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"resource-position-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    assert(game.size() == 54391 && to_hex(sha256(game))
        == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    for (unsigned i = 0; i < 65536; ++i)
        put(i, i >= 0x100 && i - 0x100 < game.size() ? game[i - 0x100] : 0);
    assert(memory.apply(setup).accepted);
    setup = {"resource-position-host", true, {}};
    word(0x2aa0, 2); word(0xdb08, 3); put(0xda29, 4); put(0xda26, 1);
    put(0xda1d, 3); put(0x5dfe, 0); put(0x5df2, 0); word(0xda27, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.status_update_dispatch = true; prior.next_instruction = 0x7b8f; prior.next_target = 0xa144;
    const auto position = advance_millennium_dos_resource_status_position(game, prior, memory);
    assert(position.accepted && !position.drawing_required && position.checkpoint.next_instruction == 0x7b92);
    assert(memory.apply(position.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda37) == 4 && memory.read_dos_owned_byte(cs, 0xda38) == 8);
    const auto scan = begin_millennium_dos_resource_status_object_scan(game, position.checkpoint, memory);
    assert(scan.accepted && scan.checkpoint.next_instruction == 0x7b95 && scan.checkpoint.next_target == 0xc3f7);
    assert(memory.apply(scan.effects).accepted);
    setup = {"resource-position-draw", true, {}};
    put(0x5df2, 1); word(0xda27, 2);
    assert(memory.apply(setup).accepted);
    const auto draw = advance_millennium_dos_resource_status_position(game, prior, memory);
    assert(draw.accepted && draw.drawing_required && draw.checkpoint.next_target == 0xd451);
    assert(!begin_millennium_dos_resource_status_object_scan(game, draw.checkpoint, memory).accepted);
    setup = {"resource-position-overflow", true, {}}; word(0x2aa0, 1000);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_resource_status_position(game, prior, memory).accepted);
}
