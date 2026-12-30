#pragma once

#include "engine/millennium_dos_calendar_display_resume_eon.hpp"
#include "engine/millennium_dos_int1c_prefix_eon.hpp"
#include "engine/millennium_dos_bios_keyboard_init_eon.hpp"
#include "millennium_dos_idle_calendar_cycle_test.hpp"
#include <cassert>

// Original code is hash-verified by each planner. The installed vector,
// interrupted map checkpoint and BIOS frame are explicit synthetic host
// fixtures. No live timer or renderer execution is asserted by this test.
inline void test_millennium_dos_calendar_chain(std::span<const std::uint8_t> game) {
    test_millennium_dos_idle_calendar_cycle(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    const auto bios = prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, true});
    assert(bios.accepted && memory.apply(bios.effects).accepted);
    NativeRuntimeEffectBatch setup{"test-calendar-chain", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x41acU, 0x94U}, {0x430eU, 1U}, {0x40afU, 42U},
             {0x4f74U, 0x52U}, {0x4ef3U, 14U}, {0x7384U, 0x8bU}, {0x4140U, 0x1cU},
             {0x7be2U, 0x18U}, {0x4f26U, 0x1fU}, {0x52f9U, 0x1aU},
             {0xa337U, 0x0aU}, {0xa370U, 7U}, {0xa386U, 0x0fU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(0, 0x70, 0xac); put(0, 0x71, 0x41); put(0, 0x72, 0); put(0, 0x73, 0x40);
    for (unsigned at : {0x4038U, 0x4039U, 0x403aU, 0x403bU, 0x40eeU, 0x40f0U,
             0x40f2U, 0x40fbU, 0xda1bU, 0xda19U, 0xa1a0U, 0xda30U, 0x40f8U})
        put(cs, at, 0);
    put(cs, 0x4088, 1); put(cs, 0x4037, 0); put(cs, 0x40ed, 0);
    put(cs, 0x40ef, 5); put(cs, 0x40f1, 6); put(cs, 0x40f3, 0xbb); put(cs, 0x40f4, 0x4f);
    put(cs, 0xda16, 1); put(cs, 0xda17, 1); put(cs, 0xda18, 0xe7);
    put(cs, 0xda1c, 31); put(cs, 0x40f7, 3);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxTimerHookEonCheckpoint hook;
    hook.generation = 1; hook.game_segment = cs;
    MillenniumDosPostGxSequenceCheckpoint map;
    map.generation = 1; map.game_segment = cs; map.map_navigation = map.map_function_ten = true;
    map.next_instruction = 0x73cc; map.next_target = 0x7bcb;
    const auto irq = advance_millennium_dos_int1c_calendar(game, hook, map, memory, {1, 1, true});
    assert(irq.accepted && memory.apply(irq.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda16) == 2);
    // The status selector and $7bee caller are admitted separately. Their
    // continuation is supplied explicitly here, with no claimed execution.
    NativeRuntimeEffectBatch selector{"test-calendar-status-selector", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda1d},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda03},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(selector).accepted);
    auto caller = map;
    caller.status_callsite = MillenniumDosStatusCallsite::map_loop;
    caller.status_update_dispatch = true; caller.next_instruction = 0x7be2; caller.next_target = 0;
    const auto begin = begin_millennium_dos_calendar_display(game, caller, memory);
    assert(begin.accepted && begin.checkpoint.calendar_display_active && memory.apply(begin.effects).accepted);
    // The shared renderer is covered separately. Supply its explicit return
    // boundary and its $4f07 effect for this continuation-only test.
    NativeRuntimeEffectBatch rendered{"test-calendar-render-return", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x4f07},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(rendered).accepted);
    auto returned = begin.checkpoint; returned.next_target = 0;
    const auto finish = finish_millennium_dos_calendar_display(game, returned, memory);
    assert(finish.accepted && memory.apply(finish.effects).accepted);
    const auto resume = resume_millennium_dos_calendar_display(game, finish.checkpoint, memory);
    assert(resume.accepted && resume.checkpoint.next_instruction == 0x73cf
        && resume.checkpoint.next_target == 0xa2a0);
    assert(memory.read_dos_owned_byte(cs, 0xda1b) == 0
        && memory.read_dos_owned_byte(cs, 0xda03) == 0
        && memory.read_dos_owned_byte(cs, 0x40ed) == 1);
}
