#pragma once

#include "engine/millennium_dos_bios_keyboard_init_eon.hpp"
#include <cassert>

inline void test_millennium_dos_bios_keyboard_init() {
    using namespace eon;
    NativeRuntimeMemory memory;
    assert(!prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, false}).accepted);
    assert(!prepare_millennium_dos_bios_keyboard(memory, {0, 0x42, true}).accepted);
    const auto init = prepare_millennium_dos_bios_keyboard(memory, {1, 0x42, true});
    assert(init.accepted && memory.apply(init.effects).accepted);
    assert(memory.read_dos_owned_byte(0x40, 0x17) == 0x42);
    assert(memory.read_dos_owned_byte(0, 0x41a) == 0x1e);
    assert(memory.read_dos_owned_byte(0, 0x41c) == 0x1e);
    assert(!memory.read_dos_owned_byte(0, 0x41e));
    assert(!prepare_millennium_dos_bios_keyboard(memory, {1, 0, true}).accepted);
    NativeRuntimeMemory partial;
    NativeRuntimeEffectBatch seed{"test-partial-bda", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x40, 0x1b},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(partial.apply(seed).accepted);
    assert(!prepare_millennium_dos_bios_keyboard(partial, {1, 0, true}).accepted);
}
