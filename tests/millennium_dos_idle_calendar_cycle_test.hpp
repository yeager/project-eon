#pragma once

#include "engine/millennium_dos_minute_callback_eon.hpp"
#include "engine/millennium_dos_calendar_display_resume_eon.hpp"
#include "engine/millennium_dos_energy_map_poll_eon.hpp"
#include "engine/millennium_dos_bios_keyboard_init_eon.hpp"
#include <array>
#include <cassert>

// Exercise the idle map and two actual scheduled minute callbacks. The
// renderer return is supplied at its separately tested boundary.
inline void test_millennium_dos_idle_calendar_cycle(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    const auto bios = prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, true});
    assert(bios.accepted && memory.apply(bios.effects).accepted);
    NativeRuntimeEffectBatch setup{"test-idle-calendar-code", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    std::array<bool, 65536> seeded{};
    for (const auto& [start, count] : {std::pair{0x41acU, 0x94U}, {0x430eU, 1U},
             {0x40afU, 46U}, {0x40d9U, 4U}, {0x4f45U, 0x7fU}, {0x4ef3U, 14U},
             {0x4f26U, 0x1fU}, {0x52f9U, 0x1aU}, {0x7bcbU, 0x2fU},
             {0xa337U, 0x0aU}, {0xa370U, 7U}, {0xa386U, 0x0fU},
             {0x7601U, 0x19U}, {0x7610U, 0xbfU}, {0x76e9U, 7U}, {0x75c8U, 0x2bU}, {0x75afU, 2U},
             {0x09faU, 0x51U}, {0x0a4bU, 0x98U}, {0xd3cfU, 0x0cU},
             {0x0f05U, 7U}, {0xd3dbU, 0x31U}, {0x0b5bU, 0x0cU}, {0x0ebbU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i) {
            const auto at = start + i;
            if (!seeded[at]) { put(cs, at, game[at - 0x100U]); seeded[at] = true; }
        }
    put(0, 0x70, 0xac); put(0, 0x71, 0x41); put(0, 0x72, 0); put(0, 0x73, 0x40);
    for (unsigned at : {0x4038U, 0x4039U, 0x403aU, 0x403bU, 0x4037U, 0x40eeU,
             0x40fbU, 0x40f8U, 0x4088U, 0xda1bU, 0xda1dU, 0xda03U,
             0xa1a0U, 0xda30U, 0xda3aU, 0xda1eU, 0x75a8U, 0x75aeU, 0x75a9U, 0x07d9U,
             0x07f9U, 0x40edU, 0xda19U, 0x4f07U}) put(cs, at, at == 0x4088U ? 1 : 0);
    for (unsigned at = 0x07da; at < 0x07ea; ++at) put(cs, at, 0);
    for (unsigned at = 0x2fbf; at < 0x2fbf + 10U * 8U; ++at) put(cs, at, 0);
    put(cs, 0x40ef, 0x43); put(cs, 0x40f0, 4); put(cs, 0x40f1, 0x44); put(cs, 0x40f2, 4);
    put(cs, 0x40f3, 0x45); put(cs, 0x40f4, 0x4f);
    put(cs, 0xda15, 0); put(cs, 0xda16, 1); put(cs, 0xda17, 1);
    put(cs, 0xda18, 0xe7); put(cs, 0xda1c, 31); put(cs, 0x40f7, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxTimerHookEonCheckpoint hook;
    hook.generation = 1; hook.game_segment = cs;
    MillenniumDosPostGxSequenceCheckpoint idle;
    idle.generation = 1; idle.game_segment = cs; idle.next_instruction = 0x760f; idle.next_target = 0x7610;

    for (unsigned cycle = 0; cycle < 2; ++cycle) {
        const auto due = advance_millennium_dos_int1c_minute(game, hook, idle, memory,
            {1, 1U + cycle * 1092U, true});
        assert(due.accepted && memory.apply(due.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda1b) == 1);
        auto input = advance_millennium_dos_map_input_idle(game, idle, memory);
        assert(input.accepted && input.checkpoint.next_instruction == 0xd3d8);
        auto status = advance_millennium_dos_status_update_idle(game, input.checkpoint, memory);
        assert(status.accepted);
        if (status.checkpoint.next_instruction == 0xd3db) {
            assert(memory.apply(status.effects).accepted);
            // The minute callback can leave $da03 clear. The next ordinary
            // IRQ sets it before the calendar can be displayed.
            const auto tick = advance_millennium_dos_int1c_prefix(game, hook, memory,
                {1, 2U + cycle * 1092U, true});
            assert(tick.accepted && !tick.callback && memory.apply(tick.effects).accepted);
            status = advance_millennium_dos_status_update_idle(game, input.checkpoint, memory);
        }
        assert(status.accepted && status.checkpoint.next_instruction == 0x7be2);
        const auto begin = begin_millennium_dos_calendar_display(game, status.checkpoint, memory);
        assert(begin.accepted && memory.apply(begin.effects).accepted);
        NativeRuntimeEffectBatch renderer{"test-idle-calendar-render-return-" + std::to_string(cycle), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x4f07},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
        assert(memory.apply(renderer).accepted);
        auto returned = begin.checkpoint; returned.next_target = 0;
        const auto finish = finish_millennium_dos_calendar_display(game, returned, memory);
        assert(finish.accepted && memory.apply(finish.effects).accepted);
        const auto resume = resume_millennium_dos_calendar_display(game, finish.checkpoint, memory);
        assert(resume.accepted && resume.checkpoint.next_instruction == 0xd3db);
        assert(memory.read_dos_owned_byte(cs, 0xda1b) == 0
            && memory.read_dos_owned_byte(cs, 0xda03) == 0
            && memory.read_dos_owned_byte(cs, 0xda15) == cycle + 1U);
        const auto poll = advance_millennium_dos_energy_map_poll(game, resume.checkpoint, memory,
            MillenniumDosMouseState{});
        assert(poll.accepted && poll.checkpoint.next_instruction == 0x760f && poll.checkpoint.next_target == 0x7610);
        idle = poll.checkpoint;
        if (cycle == 0) {
            for (unsigned n = 0; n < 1090; ++n) {
                const auto ordinary = advance_millennium_dos_int1c_prefix(game, hook, memory, {1, 3U + n, true});
                assert(ordinary.accepted && !ordinary.callback && memory.apply(ordinary.effects).accepted);
            }
        }
    }
}
