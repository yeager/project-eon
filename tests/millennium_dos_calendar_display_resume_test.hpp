#pragma once

#include "engine/millennium_dos_calendar_display_resume_eon.hpp"
#include <cassert>

inline void test_millennium_dos_calendar_display_resume(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-calendar-resume", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xa337U, 0x0aU}, {0xa370U, 7U},
             {0xa386U, 0x0fU}, {0x7bf6U, 4U}, {0x73ccU, 3U}, {0xd3d8U, 3U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (unsigned at : {0xda1bU, 0xda03U, 0xda1dU, 0xa1a0U, 0xda30U, 0x40f8U}) put(at, 0);
    put(0x40f7, 9);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.status_update_dispatch = true;
    sequence.next_instruction = 0x7bf6; sequence.next_target = 0xa337;
    auto step = resume_millennium_dos_calendar_display(game, sequence, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0xd3db
        && step.checkpoint.next_target == 0x0f05 && step.checkpoint.ax == 9
        && !step.checkpoint.status_update_dispatch && step.effects.effects.empty());
    sequence.map_function_ten = true;
    step = resume_millennium_dos_calendar_display(game, sequence, memory);
    assert(step.accepted && step.checkpoint.next_instruction == 0x73cf
        && step.checkpoint.next_target == 0xa2a0);
    NativeRuntimeMemory absent;
    assert(!resume_millennium_dos_calendar_display(game, sequence, absent).accepted);
    NativeRuntimeEffectBatch active{"test-calendar-active", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa1a0},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(active).accepted);
    assert(!resume_millennium_dos_calendar_display(game, sequence, memory).accepted);
}
