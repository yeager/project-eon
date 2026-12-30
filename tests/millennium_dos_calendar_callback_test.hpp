#pragma once

#include "engine/millennium_dos_calendar_callback_eon.hpp"
#include <cassert>

inline void test_millennium_dos_calendar_callback(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-calendar-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x41acU, 0x90U}, {0x4f74U, 0x52U},
             {0x4ef3U, 14U}, {0x7384U, 0x8bU}, {0x4140U, 0x1cU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (unsigned at : {0x40edU, 0x40eeU, 0x40f7U, 0x40f8U, 0x40fbU,
             0xda1bU, 0xda1dU}) put(at, 0);
    put(0x40ef, 5); put(0x40f0, 0); put(0x40f1, 6); put(0x40f2, 0);
    put(0x40f3, 0xbb); put(0x40f4, 0x4f);
    put(0xda16, 31); put(0xda17, 12); put(0xda18, 0xe7); put(0xda19, 7);
    put(0xda1c, game[0x4ef3U - 0x100U + 12U]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = sequence.map_function_ten = true;
    sequence.next_instruction = 0x73cc; sequence.next_target = 0x7bcb;
    using D = MillenniumDosCalendarDelivery;
    assert(!advance_millennium_dos_calendar_callback(game, sequence, memory, D::unconfirmed).accepted);
    {
        auto f10_memory = memory;
        auto counter = NativeRuntimeEffectBatch{"test-calendar-f10-counter", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x40ef}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0x17}}};
        assert(f10_memory.apply(counter).accepted);
        const auto f10 = advance_millennium_dos_calendar_callback(game, sequence, f10_memory, D::eon_timer_irq);
        assert(f10.accepted && f10_memory.apply(f10.effects).accepted);
        auto wait = sequence;
        wait.next_instruction = 0x73cf; wait.next_target = 0xa2a0;
        assert(advance_millennium_dos_calendar_callback(game, wait, memory, D::eon_timer_irq).accepted);
        wait.next_instruction = 0x73d2; wait.next_target = 0;
        assert(advance_millennium_dos_calendar_callback(game, wait, memory, D::eon_timer_irq).accepted);
        wait.map_function_nine = true;
        assert(!advance_millennium_dos_calendar_callback(game, wait, memory, D::eon_timer_irq).accepted);
        assert(f10_memory.read_dos_owned_byte(cs, 0xda1d) == 3);
        assert(f10_memory.read_dos_owned_byte(cs, 0x40ef) == 0);
        // A pending day can defer the callback while the IRQ counter grows
        // beyond the initial F10 value.
        auto delayed = memory;
        counter.id = "test-calendar-delayed";
        counter.effects[0].value = 0x18;
        assert(delayed.apply(counter).accepted);
        assert(advance_millennium_dos_calendar_callback(game, sequence, delayed, D::eon_timer_irq).accepted);
        counter.id = "test-calendar-not-due";
        counter.effects[0].value = 4;
        assert(f10_memory.apply(counter).accepted);
        assert(!advance_millennium_dos_calendar_callback(game, sequence, f10_memory, D::eon_timer_irq).accepted);
    }
    auto step = advance_millennium_dos_calendar_callback(game, sequence, memory, D::eon_timer_irq);
    assert(step.accepted && step.checkpoint.next_instruction == 0x4213);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda16) == 1
        && memory.read_dos_owned_byte(cs, 0xda17) == 1
        && memory.read_dos_owned_byte(cs, 0xda18) == 0xe8
        && memory.read_dos_owned_byte(cs, 0xda1c) == 31
        && memory.read_dos_owned_byte(cs, 0xda1d) == 3
        && memory.read_dos_owned_byte(cs, 0x40ef) == 0
        && memory.read_dos_owned_byte(cs, 0x40f7) == 0);
    assert(!advance_millennium_dos_calendar_callback(game, sequence, memory, D::eon_timer_irq).accepted);
}
