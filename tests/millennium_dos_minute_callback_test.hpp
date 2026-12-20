#pragma once

#include "engine/millennium_dos_minute_callback_eon.hpp"
#include "engine/millennium_dos_bios_keyboard_init_eon.hpp"
#include <cassert>

// Original instruction bytes, synthetic owned interrupt and calendar state.
inline void test_millennium_dos_minute_callback(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    const auto bios = prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, true});
    assert(bios.accepted && memory.apply(bios.effects).accepted);
    NativeRuntimeEffectBatch setup{"test-minute-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x41acU, 0x94U}, {0x430eU, 1U},
             {0x40afU, 46U}, {0x4f45U, 0x7fU}, {0x4ef3U, 14U}, {0x76e9U, 7U}, {0x7601U, 0x19U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(0, 0x70, 0xac); put(0, 0x71, 0x41); put(0, 0x72, 0); put(0, 0x73, 0x40);
    put(cs, 0x4038, 0x34); put(cs, 0x4039, 0x12);
    put(cs, 0x403a, 0); put(cs, 0x403b, 0xf0);
    put(cs, 0x4088, 1); put(cs, 0x4037, 0);
    put(cs, 0x40ed, 0xff); put(cs, 0x40ee, 0);
    put(cs, 0x40ef, 0x43); put(cs, 0x40f0, 4);
    put(cs, 0x40f1, 0x44); put(cs, 0x40f2, 4);
    put(cs, 0x40f3, 0x45); put(cs, 0x40f4, 0x4f);
    put(cs, 0x40fb, 0); put(cs, 0xda1b, 0); put(cs, 0xda15, 58);
    put(cs, 0xda14, 23); put(cs, 0xda16, 31); put(cs, 0xda17, 12);
    put(cs, 0xda18, 0xe7); put(cs, 0xda19, 7);
    put(cs, 0xda1c, game[0x4ef3U - 0x100U + 12U]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxTimerHookEonCheckpoint hook;
    hook.generation = 1; hook.game_segment = cs; hook.prior_offset = 0x1234;
    hook.prior_segment = 0xf000; hook.prior_vector_initialized = true;
    MillenniumDosPostGxSequenceCheckpoint map;
    map.generation = 1; map.game_segment = cs; map.map_navigation = true;
    map.next_instruction = 0x76e9; map.next_target = 0x0b76;
    const MillenniumDosInt1cDelivery delivery{1, 1, true};
    assert(!advance_millennium_dos_int1c_minute(game, hook, map, memory, {1, 1, false}).accepted);
    auto detached = map; detached.next_instruction = 0x73cc;
    assert(!advance_millennium_dos_int1c_minute(game, hook, detached, memory, delivery).accepted);
    const auto ordinary = advance_millennium_dos_int1c_minute(game, hook, map, memory, delivery);
    assert(ordinary.accepted && ordinary.next_instruction == 0x4213);
    auto idle_map = map;
    idle_map.map_navigation = false; idle_map.next_instruction = 0x760f; idle_map.next_target = 0x7610;
    const auto idle_tick = advance_millennium_dos_int1c_minute(game, hook, idle_map, memory, delivery);
    assert(idle_tick.accepted && idle_tick.next_instruction == 0x4213);
    idle_map.next_target = 0x9ece;
    assert(!advance_millennium_dos_int1c_minute(game, hook, idle_map, memory, delivery).accepted);
    auto after = memory;
    assert(after.apply(ordinary.effects).accepted);
    assert(after.read_dos_owned_byte(cs, 0xda15) == 59
        && after.read_dos_owned_byte(cs, 0xda14) == 23
        && after.read_dos_owned_byte(cs, 0x40ed) == 0
        && after.read_dos_owned_byte(cs, 0x40ee) == 1
        && after.read_dos_owned_byte(cs, 0x40ef) == 0
        && after.read_dos_owned_byte(cs, 0xda1b) == 1);
    NativeRuntimeEffectBatch change{"test-minute-rollover", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda15},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 59}}};
    assert(memory.apply(change).accepted);
    const auto rollover = advance_millennium_dos_int1c_minute(game, hook, map, memory, delivery);
    assert(rollover.accepted && memory.apply(rollover.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda15) == 0
        && memory.read_dos_owned_byte(cs, 0xda14) == 0
        && memory.read_dos_owned_byte(cs, 0xda16) == 1
        && memory.read_dos_owned_byte(cs, 0xda17) == 1
        && memory.read_dos_owned_byte(cs, 0xda18) == 0xe8
        && memory.read_dos_owned_byte(cs, 0xda1d) == 0);
    assert(!advance_millennium_dos_int1c_minute(game, hook, map, memory, delivery).accepted);
}
