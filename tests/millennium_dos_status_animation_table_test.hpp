#pragma once

#include "engine/millennium_dos_status_animation_timer_reset.hpp"
#include <cassert>

inline void test_millennium_dos_status_animation_table(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    auto memory = initial;
    NativeRuntimeEffectBatch state{"status-table-fixture", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 1}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda05}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 3}}};
    assert(memory.apply(state).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.status_update_dispatch = true; prior.status_callsite = MillenniumDosStatusCallsite::main_loop;
    prior.status_animation_stage = MillenniumDosStatusAnimationStage::table_pending;
    prior.status_animation_saved_increment = 3;
    prior.next_instruction = 0xa43b; prior.next_target = 0xabe6;
    const auto result = finish_millennium_dos_status_animation_table(game, prior, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.effects.effects.size() == 512 && !result.checkpoint.next_target);
    assert(memory.apply(result.effects).accepted);
    auto returned = result.checkpoint;
    returned.status_animation_stage = MillenniumDosStatusAnimationStage::table_returned;
    const auto timer = finish_millennium_dos_status_animation_timer_reset(game, returned, memory);
    if (!timer.accepted) throw std::runtime_error(timer.error);
    assert(timer.checkpoint.next_instruction == 0x7bf9 && !timer.checkpoint.next_target
        && timer.checkpoint.status_callsite == prior.status_callsite);
    const auto first = memory.read_dos_owned_byte(cs, 0x40e9);
    const auto second = memory.read_dos_owned_byte(cs, 0x40eb);
    const auto tick = memory.read_dos_owned_byte(cs, 0x40ef);
    assert(first && second && tick && memory.apply(timer.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x40f1) == first
        && memory.read_dos_owned_byte(cs, 0x40f3) == second
        && memory.read_dos_owned_byte(cs, 0x40f5) == tick
        && memory.read_dos_owned_byte(cs, 0x40fb) == 1
        && memory.read_dos_owned_byte(cs, 0x40f9) == 0);
    returned.next_target = 0xabe6;
    assert(!finish_millennium_dos_status_animation_timer_reset(game, returned, memory).accepted);
    const auto x0 = memory.read_dos_owned_byte(cs, 0xa65c);
    const auto x1 = memory.read_dos_owned_byte(cs, 0xa65d);
    const auto m0 = memory.read_dos_owned_byte(cs, 0xa65e);
    const auto m1 = memory.read_dos_owned_byte(cs, 0xa65f);
    assert(x0 && x1 && m0 && m1);
    const unsigned base = 0xa9c2U + 0x40U + ((*x0 | (static_cast<unsigned>(*x1) << 8U)) * 2U);
    for (unsigned delta : {0U, 2U, 32U, 34U}) {
        assert(memory.read_dos_owned_byte(cs, base + delta) == *m1);
        assert(memory.read_dos_owned_byte(cs, base + delta + 1U) == *m0);
    }
    prior.next_target = 0;
    assert(!finish_millennium_dos_status_animation_table(game, prior, memory).accepted);
}
