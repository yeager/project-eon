#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_status_callsite_return.hpp"
#include <cassert>

inline void test_millennium_dos_active_status_dispatch(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-active-status-dispatch", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3d8U, 6U}, {0x7bcbU, 0x2fU},
             {0xa337U, 0x31U}, {0xa370U, 7U}, {0xa386U, 9U}, {0x4111U, 0x13U},
             {0x4193U, 0x17U}, {0xa553U, 0x47U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (unsigned at : {0xda1dU, 0xda03U, 0xa19eU, 0xa19fU, 0x40f5U, 0x40f6U,
             0x40d9U, 0x40daU, 0x40dbU, 0x40dcU, 0xda31U, 0xda32U, 0xda16U, 0xda17U}) put(at, 0);
    put(0xa1a0, 1); put(0xda30, 1); put(0x27c4, 0); put(0x27c5, 0x30);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.next_instruction = 0xd3d8;
    prior.next_target = 0x7bcb;
    auto step = advance_millennium_dos_status_update_idle(game, prior, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0xa344
        && step.checkpoint.next_target == 0xa553 && memory.apply(step.effects).accepted);
    step = advance_millennium_dos_status_update_idle(game, step.checkpoint, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0xa352
        && step.checkpoint.next_target == 0xbd7 && memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xa1a0) == 0 && memory.read_dos_owned_byte(cs, 0x301a) == 3);
    NativeRuntimeEffectBatch returns{"test-status-callsite-code", true, {}};
    for (const auto& [start, count] : {std::pair{0xa367U, 1U}, {0x7bf6U, 4U}, {0x73ccU, 3U}})
        for (unsigned i = 0; i < count; ++i)
            returns.effects.push_back({returns.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    assert(memory.apply(returns).accepted);
    auto returned = prior;
    returned.status_update_dispatch = true;
    returned.next_instruction = 0xa367; returned.next_target = 0;
    assert(!finish_millennium_dos_status_callsite(game, returned, memory).accepted);
    for (const auto call : {MillenniumDosStatusCallsite::main_loop, MillenniumDosStatusCallsite::map_loop}) {
        returned.status_callsite = call;
        const auto finished = finish_millennium_dos_status_callsite(game, returned, memory);
        assert(finished.accepted && !finished.checkpoint.status_update_dispatch
            && finished.checkpoint.status_callsite == MillenniumDosStatusCallsite::none);
        assert(finished.checkpoint.next_instruction == (call == MillenniumDosStatusCallsite::main_loop ? 0xd3db : 0x73cf));
        assert(finished.checkpoint.next_target == (call == MillenniumDosStatusCallsite::main_loop ? 0x0f05 : 0xa2a0));
    }
}
