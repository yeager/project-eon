#pragma once

#include "engine/millennium_dos_hour_callback_eon.hpp"
#include "engine/millennium_dos_bios_keyboard_init_eon.hpp"
#include <cassert>

inline void test_millennium_dos_hour_callback(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    const auto bios = prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, true});
    assert(bios.accepted && memory.apply(bios.effects).accepted);
    // Synthetic owned pre-interrupt state; instruction bytes come from the
    // supplied executable. This does not claim an observed BIOS delivery.
    NativeRuntimeEffectBatch setup{"test-hour-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x41acU, 0x94U}, {0x430eU, 1U},
             {0x40afU, 42U}, {0x4fc4U, 9U}, {0x4f5fU, 0x65U},
             {0x4124U, 0x1cU}, {0x737eU, 6U}, {0x73ccU, 0x1bU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(0, 0x70, 0xac); put(0, 0x71, 0x41); put(0, 0x72, 0); put(0, 0x73, 0x40);
    put(cs, 0x4038, 0x34); put(cs, 0x4039, 0x12);
    put(cs, 0x403a, 0); put(cs, 0x403b, 0xf0);
    put(cs, 0x4088, 1); put(cs, 0x4037, 0);
    put(cs, 0x40ed, 0xff); put(cs, 0x40ee, 0);
    put(cs, 0x40ef, 5); put(cs, 0x40f0, 0);
    put(cs, 0x40f1, 6); put(cs, 0x40f2, 0);
    put(cs, 0x40f3, 0xc4); put(cs, 0x40f4, 0x4f);
    put(cs, 0x40fb, 0); put(cs, 0xda1b, 0); put(cs, 0xda14, 22);
    put(cs, 0xda16, 31); put(cs, 0xda17, 12); put(cs, 0xda18, 0xe7);
    put(cs, 0xda19, 7); put(cs, 0xda1c, game[0x4ef3U - 0x100U + 12U]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxTimerHookEonCheckpoint hook;
    hook.generation = 1; hook.game_segment = cs; hook.prior_offset = 0x1234;
    hook.prior_segment = 0xf000; hook.prior_vector_initialized = true;
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = sequence.map_function_nine = true;
    sequence.next_instruction = 0x73cc; sequence.next_target = 0x7bcb;
    const MillenniumDosInt1cDelivery delivery{1, 1, true};
    assert(millennium_dos_int1c_function_wait_checkpoint(sequence));
    assert(!advance_millennium_dos_int1c_hour(game, hook, sequence, memory, {1, 1, false}).accepted);
    auto wrong = sequence; wrong.map_function_ten = true;
    assert(!advance_millennium_dos_int1c_hour(game, hook, wrong, memory, delivery).accepted);
    auto wait = sequence;
    wait.next_instruction = 0x73cf; wait.next_target = 0xa2a0;
    assert(millennium_dos_int1c_function_wait_checkpoint(wait));
    assert(advance_millennium_dos_int1c_hour(game, hook, wait, memory, delivery).accepted);
    wait.next_instruction = 0x73d2; wait.next_target = 0;
    assert(millennium_dos_int1c_function_wait_checkpoint(wait));
    assert(advance_millennium_dos_int1c_hour(game, hook, wait, memory, delivery).accepted);
    wait.next_target = 0xa2a0;
    assert(!millennium_dos_int1c_function_wait_checkpoint(wait));
    assert(!advance_millennium_dos_int1c_hour(game, hook, wait, memory, delivery).accepted);
    auto midnight = memory;
    NativeRuntimeEffectBatch change{"test-hour-midnight", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda14},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 23}}};
    assert(midnight.apply(change).accepted);
    assert(!advance_millennium_dos_int1c_hour(game, hook, sequence, midnight, delivery).accepted);
    assert(!advance_millennium_dos_int1c_hour_midnight(game, hook, sequence, memory, delivery).accepted);
    const auto rollover = advance_millennium_dos_int1c_hour_midnight(game, hook, sequence, midnight, delivery);
    assert(rollover.accepted && rollover.callback == 0x4fc4 && rollover.next_instruction == 0x4213);
    assert(midnight.apply(rollover.effects).accepted);
    assert(midnight.read_dos_owned_byte(cs, 0xda14) == 0
        && midnight.read_dos_owned_byte(cs, 0xda16) == 1
        && midnight.read_dos_owned_byte(cs, 0xda17) == 1
        && midnight.read_dos_owned_byte(cs, 0xda18) == 0xe8
        && midnight.read_dos_owned_byte(cs, 0xda19) == 7
        && midnight.read_dos_owned_byte(cs, 0xda1c) == game[0x4ef3U - 0x100U + 1U]
        && midnight.read_dos_owned_byte(cs, 0xda1b) == 1
        && midnight.read_dos_owned_byte(cs, 0xda1d) == 1);
    auto invalid = memory;
    NativeRuntimeEffectBatch bad_date{"test-hour-bad-date", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda14},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 23},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda1c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(invalid.apply(bad_date).accepted);
    assert(!advance_millennium_dos_int1c_hour_midnight(game, hook, sequence, invalid, delivery).accepted);
    auto ordinary_day = memory;
    NativeRuntimeEffectBatch next_day{"test-hour-next-day", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda14},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 23},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda16},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 30}}};
    assert(ordinary_day.apply(next_day).accepted);
    const auto day_step = advance_millennium_dos_int1c_hour_midnight(game, hook, sequence, ordinary_day, delivery);
    assert(day_step.accepted && ordinary_day.apply(day_step.effects).accepted);
    assert(ordinary_day.read_dos_owned_byte(cs, 0xda14) == 0
        && ordinary_day.read_dos_owned_byte(cs, 0xda16) == 31
        && ordinary_day.read_dos_owned_byte(cs, 0xda17) == 12
        && ordinary_day.read_dos_owned_byte(cs, 0xda18) == 0xe7);
    const auto result = advance_millennium_dos_int1c_hour(game, hook, sequence, memory, delivery);
    assert(result.accepted && result.callback == 0x4fc4 && result.next_instruction == 0x4213);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x40ed) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x40ee) == 1);
    assert(memory.read_dos_owned_byte(cs, 0x40ef) == 0);
    assert(memory.read_dos_owned_byte(cs, 0xda14) == 23);
    assert(memory.read_dos_owned_byte(cs, 0xda1b) == 1);
    assert(memory.read_dos_owned_byte(cs, 0xda1d) == 1);
}
