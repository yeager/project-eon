#include "engine/millennium_dos_resource_assignment_status.hpp"

#include <cassert>

void test_millennium_dos_resource_assignment_status(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000;
    assert(game.size() == 54391 && to_hex(sha256(game))
        == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"resource-status-source-image", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < 65536; ++i)
        put(cs, i, i >= 0x100 && i - 0x100 < game.size() ? game[i - 0x100] : 0);
    assert(memory.apply(setup).accepted);
    setup = {"resource-status-host-fixture", true, {}};
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0xda27, 2);
    put(cs, 0xda1d, 3); put(cs, 0xdad6, 7); put(cs, 0xdad7, 7); put(cs, 0xda41, 0);
    put(cs, 0xda42, 0); word(cs, 0xda43, 0);
    put(cs, 0xda45, 1); put(cs, 0xdb15, 2); put(cs, 0xdb46, 199); put(cs, 0xdb12, 9);
    for (unsigned i = 0; i < 0x2a; ++i) put(cs, 0xda6fU + i, static_cast<std::uint8_t>(i));
    for (unsigned i = 0; i < 0xa0; ++i) put(pool, 4U + i, 0);
    assert(memory.apply(setup).accepted);
    setup = {"resource-status-objects", true, {}};
    for (unsigned i = 0; i < 2; ++i) {
        const unsigned at = 4U + i * 0x50U;
        put(pool, at, 2);
        for (unsigned j = 1; j <= 10; ++j) put(pool, at + j, static_cast<std::uint8_t>(j + i * 16));
        put(pool, at + 0x1aU, 12);
        put(pool, at + 0x40U, static_cast<std::uint8_t>(i));
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.status_update_dispatch = true; prior.next_instruction = 0x7b95; prior.next_target = 0xc3f7;
    assert(!advance_millennium_dos_status_resource_assignment(game, prior, memory, 1, std::nullopt).accepted);
    auto invalid = prior; invalid.status_update_selector_one = true;
    assert(!advance_millennium_dos_status_resource_assignment(game, invalid, memory, 1, 0x0300).accepted);
    const auto step = advance_millennium_dos_status_resource_assignment(game, prior, memory, 1, 0x0300);
    assert(step.accepted && step.assigned && step.memory && step.checkpoint.next_instruction == 0x7b98);
    const auto& assigned = *step.memory;
    assert(assigned.read_dos_owned_byte(pool, 4U + 0x50U + 0x4bU) == 0x84);
    assert(assigned.read_dos_owned_byte(cs, 0xda33) == 0x54);
    assert(assigned.read_dos_owned_byte(cs, 0xdad6) == 0);
    assert(assigned.read_dos_owned_byte(cs, 0xdad7) == 7);
    assert(assigned.read_dos_owned_byte(cs, 0xda41) == 0); // AX=$82 suppresses the flag.
    assert(assigned.read_dos_owned_byte(cs, 0xda46) == 1);
    assert(assigned.read_dos_owned_byte(cs, 0xda48) == 0x76);
    assert(assigned.read_dos_owned_byte(cs, 0xda4a) == 0x52);
    // $bd75 writes the descriptor before $bcc5 shifts the overlapping queue.
    for (unsigned i = 0; i < 10; ++i)
        assert(assigned.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xda7cU + i)) == i + 17U);
    const auto finished = finish_millennium_dos_status_resource_assignment(game, step.checkpoint, assigned);
    assert(finished.accepted && finished.memory && finished.checkpoint.next_instruction == 0x7be2);
    assert(finished.memory->read_dos_owned_byte(cs, 0xda45) == 2);
    assert(finished.memory->read_dos_owned_byte(cs, 0xdb15) == 3);
    assert(finished.memory->read_dos_owned_byte(cs, 0xdb46) == 0);
    assert(finished.memory->read_dos_owned_byte(cs, 0xdb12) == 0);
    const auto ordinary = advance_millennium_dos_status_resource_assignment(game, prior, memory, 0, 0);
    assert(ordinary.accepted && ordinary.memory && ordinary.memory->read_dos_owned_byte(cs, 0xda41) == 1);
    const auto none = advance_millennium_dos_status_resource_assignment(game, prior, memory, 15, std::nullopt);
    assert(none.accepted && !none.assigned && none.memory);
    auto busy = assigned;
    setup = {"resource-status-active-playback", true, {}};
    put(cs, 0xda42, 0x80); word(cs, 0xda43, 1);
    assert(busy.apply(setup).accepted);
    assert(!finish_millennium_dos_status_resource_assignment(game, step.checkpoint, busy).accepted);
    setup = {"resource-status-empty-active-mask", true, {}};
    word(cs, 0xda43, 0);
    assert(busy.apply(setup).accepted);
    const auto empty_mask = finish_millennium_dos_status_resource_assignment(game, step.checkpoint, busy);
    assert(empty_mask.accepted && empty_mask.memory && empty_mask.checkpoint.next_instruction == 0x7be2
        && empty_mask.checkpoint.ax == 0 && empty_mask.memory->read_dos_owned_byte(cs, 0xda42) == 0x80);
    setup = {"resource-status-corrupt-empty-scan", true, {}};
    put(cs, 0xbf55, static_cast<std::uint8_t>(game[0xbe55] ^ 1U));
    assert(busy.apply(setup).accepted);
    assert(!finish_millennium_dos_status_resource_assignment(game, step.checkpoint, busy).accepted);
}
