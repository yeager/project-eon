#pragma once

#include "engine/millennium_dos_int1c_prefix_eon.hpp"
#include "engine/millennium_dos_bios_keyboard_init_eon.hpp"
#include <cassert>

inline void test_millennium_dos_int1c_prefix(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    // The virtual BIOS owns only the flags and empty ring pointers. The
    // interrupt planner must consume those same bytes, not a second fixture.
    const auto bios = prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, true});
    assert(bios.accepted && memory.apply(bios.effects).accepted);
    NativeRuntimeEffectBatch setup{"test-int1c-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x41acU, 0x94U}, {0x430eU, 1U}, {0x40afU, 42U},
             {0x4f74U, 0x52U}, {0x4ef3U, 14U}, {0x7384U, 0x8bU}, {0x4140U, 0x1cU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(0, 0x70, 0xac); put(0, 0x71, 0x41); put(0, 0x72, 0); put(0, 0x73, 0x40);
    put(cs, 0x4038, 0x34); put(cs, 0x4039, 0x12);
    put(cs, 0x403a, 0x00); put(cs, 0x403b, 0xf0);
    put(cs, 0x4088, 1); put(cs, 0x4037, 1);
    put(cs, 0x40ed, 0xff); put(cs, 0x40ee, 0xff);
    put(cs, 0x40ef, 5); put(cs, 0x40f0, 0);
    put(cs, 0x40f1, 6); put(cs, 0x40f2, 0);
    put(cs, 0x40f3, 0xbb); put(cs, 0x40f4, 0x4f);
    put(cs, 0x40fb, 0); put(cs, 0xda1b, 0);
    put(cs, 0xda16, 31); put(cs, 0xda17, 12);
    put(cs, 0xda18, 0xe7); put(cs, 0xda19, 7);
    put(cs, 0xda1c, game[0x4ef3U - 0x100U + 12U]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxTimerHookEonCheckpoint hook;
    hook.generation = 1; hook.game_segment = cs; hook.prior_offset = 0x1234;
    hook.prior_segment = 0xf000; hook.prior_vector_initialized = true;
    MillenniumDosInt1cDelivery delivery{1, 1, true};
    assert(!advance_millennium_dos_int1c_prefix(game, hook, memory, {2, 1, true}).accepted);
    assert(!advance_millennium_dos_int1c_prefix(game, hook, memory, {1, 1, false}).accepted);
    auto wrong = hook; ++wrong.prior_offset;
    assert(!advance_millennium_dos_int1c_prefix(game, wrong, memory, delivery).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = sequence.map_function_ten = true;
    sequence.next_instruction = 0x73cc; sequence.next_target = 0x7bcb;
    auto detached = sequence; detached.generation = 2;
    assert(!advance_millennium_dos_int1c_calendar(game, hook, detached, memory, delivery).accepted);
    const auto combined = advance_millennium_dos_int1c_calendar(game, hook, sequence, memory, delivery);
    assert(combined.accepted && combined.next_instruction == 0x4213);
    auto calendar_memory = memory;
    assert(calendar_memory.apply(combined.effects).accepted);
    assert(calendar_memory.read_dos_owned_byte(cs, 0x40ed) == 0
        && calendar_memory.read_dos_owned_byte(cs, 0x40ee) == 0
        && calendar_memory.read_dos_owned_byte(cs, 0x40ef) == 0
        && calendar_memory.read_dos_owned_byte(cs, 0xda16) == 1
        && calendar_memory.read_dos_owned_byte(cs, 0xda17) == 1
        && calendar_memory.read_dos_owned_byte(cs, 0xda18) == 0xe8
        && calendar_memory.read_dos_owned_byte(cs, 0xda1b) == 1
        && calendar_memory.read_dos_owned_byte(cs, 0xda1d) == 3);
    const auto step = advance_millennium_dos_int1c_prefix(game, hook, memory, delivery);
    assert(step.accepted && step.callback == 0x4fbb && step.next_instruction == 0x4fbb
        && step.prior_vector_initialized && step.prior_offset == 0x1234);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x41aa) == 0x42);
    assert(memory.read_dos_owned_byte(0, 0x41a) == 0x1c);
    assert(memory.read_dos_owned_byte(0, 0x41c) == 0x1e);
    assert(memory.read_dos_owned_byte(cs, 0x40ed) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x40ee) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x40ef) == 0);
    // Unknown BIOS state must not be manufactured.
    NativeRuntimeMemory empty;
    assert(!advance_millennium_dos_int1c_prefix(game, hook, empty, delivery).accepted);
}
